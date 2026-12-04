// Ein Lauf ohne Freebuff: Prompt, Key-Routing, read-only Werkzeuge, ein Protokoll.
import { createWriteStream } from 'node:fs'
import { closeSync, mkdirSync, openSync, readFileSync, rmSync, writeFileSync } from 'node:fs'
import { mkdir, readdir, readFile, stat, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { pruefeBefehl } from './guard.mjs'
import { ladeEnv, pfadImBaum, schluessel } from './env.mjs'
import { korrekturHinweis, ladeVertrag, pruefeAusgabe } from './contract.mjs'
import { beginneModelllauf } from './checkpoint.mjs'
import { abschluss as boardAbschluss } from './board-gate.mjs'
import { StromWaechter } from './stream-guard.mjs'
import { rollenFehler, werkzeugeFuer } from './tools.mjs'
import { spawnSync } from 'node:child_process'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
ladeEnv()
const id = process.argv[2]
if (!id) {
  console.error('BLOCK: Lauf-ID fehlt')
  process.exit(2)
}

const dir = path.join(ROOT, 'artifacts', 'agents', 'runs', id)
const strom = createWriteStream(path.join(dir, 'run.log'), { flags: 'a' })
const basis = (process.env.AGENT_BASE_URL || 'https://integrate.api.nvidia.com/v1').replace(/\/$/, '')
const modell = process.env.AGENT_MODEL || 'nvidia/nemotron-3.5-super-vl-120b-a12b'
let maxToken = Number(process.env.AGENT_MAX_TOKENS || '32768')
const runden = Number(process.env.AGENT_ROUNDS || '2')
const schritte = Number(process.env.AGENT_STEPS || '64')


let letzteAntwort = ''
let antwortVorKorrektur = ''
let korrekturAktiv = false
const handoffZeilen = []
function merkeHandoff(text) {
  for (const zeile of String(text).split(/\r?\n/)) {
    if (/^HANDOFF\s+\{.*\}\s*$/.test(zeile) && !handoffZeilen.includes(zeile)) handoffZeilen.push(zeile)
  }
}
function ohneVertrag(text) {
  const zeilen = String(text).split(/\r?\n/)
  for (let i = zeilen.length - 1; i >= 0; i -= 1) {
    if (/^CONTRACT:\s*$/.test(zeilen[i])) return zeilen.slice(0, i).join('\n').trimEnd()
  }
  return zeilen.join('\n').trimEnd()
}
const vollstaendigeAntwort = () => {
  let text = String(letzteAntwort)
  if (korrekturAktiv && antwortVorKorrektur) {
    const analyse = ohneVertrag(antwortVorKorrektur)
    if (analyse && !text.includes(analyse)) text = `${analyse}\n\n${text.trimStart()}`
  }
  const fehlend = handoffZeilen.filter((zeile) => !text.includes(zeile))
  return fehlend.length ? `${text}\n\n${fehlend.join('\n')}` : text
}
function fehlerAusgabe(text) {
  const teile = [text || 'Kein gueltiges Ergebnis.']
  if (antwortVorKorrektur && !teile.some((teil) => teil.includes(antwortVorKorrektur))) {
    teile.push(`## Ausgabe vor der Korrektur\n\n${ohneVertrag(antwortVorKorrektur)}`)
  }
  if (letzteAntwort && !teile.some((teil) => teil.includes(letzteAntwort))) {
    teile.push(`## Letzte Ausgabe\n\n${letzteAntwort}`)
  }
  return teile.join('\n\n')
}
const ergebnisZiel = process.env.AGENT_RESULT_DIR
  ? pfadImBaum(process.env.AGENT_RESULT_DIR)
  : path.join(ROOT, '.agents_factory', 'agent_result', id)

const mitHerkunft = (text) =>
  `<!-- run:${id}${jobInfo.herkunft ? ` herkunft:${jobInfo.herkunft}` : ''}${jobInfo.kette?.length ? ` kette:${jobInfo.kette.join('>')}` : ''} -->\n\n${text}`

async function veroeffentliche() {
  if (!letzteAntwort.trim()) return
  const schreibZiel = ergebnisZiel
  await mkdir(schreibZiel, { recursive: true })
  await writeFile(path.join(schreibZiel, 'result.md'), `# ${rolle} — ${id}\n\n${mitHerkunft(vollstaendigeAntwort())}\n`, 'utf8')
  await writeFile(
    path.join(schreibZiel, 'meta.json'),
    `${JSON.stringify(metaDaten(0), null, 2)}\n`,
    'utf8',
  )
  try {
    await writeFile(path.join(schreibZiel, 'run.log'), await readFile(path.join(dir, 'run.log'), 'utf8'))
  } catch {
    // Protokoll fehlt: Ergebnis bleibt trotzdem nutzbar.
  }
}

async function fertig(code, text, grund = '') {
  if (text) await new Promise((f) => strom.write(`${text}\n`, f))
  await new Promise((f) => strom.end(f))
  if (code === 0) await veroeffentliche()
  // Abschluss der Board-Schleife: ein fertiger Lauf schreibt sein Ergebnis in
  // die geclaimte Aufgabe. Scheitert das, ist der Lauf kein Erfolg.
  if (code === 0) {
    const boardId = process.env.AGENT_BOARD_ID || ''
    const geschlossen = boardAbschluss({ boardId, runId: id, ergebnisDatei: path.join(ergebnisZiel, 'result.md') })
    if (!geschlossen.ok) {
      code = 2
      grund = `BOARD: ${geschlossen.grund}`
      text = `${text ?? ''}\n\nBOARD: BLOCK ${geschlossen.grund}`.trim()
      await new Promise((f) => strom.write(`BOARD: BLOCK ${geschlossen.grund}\n`, f))
    }
  }
  const exitDaten = `${JSON.stringify({
    exit: code,
    status: code === 0 ? 'ok' : 'blocked',
    grund,
    runId: id,
    beendet: new Date().toISOString(),
  })}\n`
  await mkdir(ergebnisZiel, { recursive: true }).catch(() => {})
  if (code !== 0) {
    await writeFile(
      path.join(ergebnisZiel, 'result.md'),
      `# ${rolle} — ${id}\n\nEXIT=${code}\n\n${mitHerkunft(fehlerAusgabe(text))}\n`,
      'utf8',
    ).catch(() => {})
  }
  await writeFile(path.join(ergebnisZiel, 'meta.json'), `${JSON.stringify(metaDaten(code), null, 2)}\n`, 'utf8').catch(() => {})
  try {
    await writeFile(path.join(ergebnisZiel, 'run.log'), await readFile(path.join(dir, 'run.log'), 'utf8'))
  } catch {
    // Protokoll fehlt: Exit und Meta bleiben erhalten.
  }
  await writeFile(path.join(ergebnisZiel, 'exit.json'), exitDaten, 'utf8').catch(() => {})
  await writeFile(path.join(dir, 'exit.json'), exitDaten, 'utf8')
  process.exit(code)
}

const WERKZEUGE = [
  {
    type: 'function',
    function: {
      name: 'run_command',
      description: 'Fuehrt genau einen read-only Shell-Befehl in der Projektwurzel aus (Git Bash).',
      parameters: { type: 'object', properties: { befehl: { type: 'string' } }, required: ['befehl'] },
    },
  },
  {
    type: 'function',
    function: {
      name: 'search_code',
      description: 'Sucht ein Regex-Muster in Dateien und nennt Pfad, Zeile und Text.',
      parameters: {
        type: 'object',
        properties: { muster: { type: 'string' }, verzeichnis: { type: 'string' } },
        required: ['muster'],
      },
    },
  },
  {
    type: 'function',
    function: {
      name: 'read_file',
      description: 'Liest eine Datei relativ zur Projektwurzel vollstaendig (bis 2 MB).',
      parameters: { type: 'object', properties: { pfad: { type: 'string' } }, required: ['pfad'] },
    },
  },
  {
    type: 'function',
    function: {
      name: 'list_dir',
      description: 'Listet ein Verzeichnis relativ zur Projektwurzel.',
      parameters: { type: 'object', properties: { pfad: { type: 'string' } }, required: ['pfad'] },
    },
  },
  {
    type: 'function',
    function: {
      name: 'fetch_url',
      description: 'Laedt eine oeffentliche https-URL als Text, hoechstens 60000 Zeichen.',
      parameters: { type: 'object', properties: { url: { type: 'string' } }, required: ['url'] },
    },
  },
]


let rolle = ''
let jobInfo = {}
try {
  jobInfo = JSON.parse(await readFile(path.join(dir, 'job.json'), 'utf8'))
  rolle = jobInfo.rolle ?? ''
} catch {
  rolle = ''
}
try {
  const altMeta = JSON.parse(await readFile(path.join(dir, 'meta.json'), 'utf8'))
  jobInfo.gestartet = jobInfo.gestartet ?? altMeta.gestartet ?? null
} catch {
  jobInfo.gestartet = jobInfo.gestartet ?? null
}
// Muss vor metaDaten initialisiert sein: ein Block vor dem Modellaufruf schreibt
// exit.json und result.md ueber fertig() und liest diese Variable.
let korrekturVersucht = false
const metaDaten = (exit) => ({
  rolle,
  id,
  modus: jobInfo.modus ?? '',
  skills: jobInfo.skills ?? [],
  freigaben: jobInfo.freigaben ?? [],
  contract: jobInfo.contract ?? { path: '.agents_factory/contracts/output.json', version: 1 },
  versuche: korrekturVersucht ? 2 : 1,
  herkunft: jobInfo.herkunft ?? null,
  kette: jobInfo.kette ?? [],
  gestartet: jobInfo.gestartet ?? null,
  modell,
  beendet: new Date().toISOString(),
  exit,
})
const vertrag = await ladeVertrag(path.join(ROOT, '.agents_factory'))
const erlaubt = werkzeugeFuer(rolle)
const fehlerRolle = rollenFehler()
const rollenBlock = !Array.isArray(erlaubt)
  ? `Rolle ${rolle} ist in roles/ nicht registriert`
  : fehlerRolle.length
    ? `Rollenkoepfe fehlerhaft: ${fehlerRolle.join('; ')}`
    : ''
if (rollenBlock) {
  // Kein Wurf: die Runtime erwartet exit.json und result.md in jedem Fall.
  console.error(`ROLLEN: BLOCK ${rollenBlock}`)
  await fertig(
    2,
    `## Block vor dem Modellaufruf\n\n${rollenBlock}\n\nroles/*.txt ist die einzige Rollenquelle. Ein fehlender oder gebrochener Rollenkopf wird nicht durch einen stillen Fallback ersetzt; der Job endet ohne Modellaufruf.`,
    rollenBlock,
  )
}
const freigaben = {
  tests: Array.isArray(jobInfo.freigaben) && jobInfo.freigaben.includes('tests'),
  scripts: Array.isArray(jobInfo.freigaben) && jobInfo.freigaben.includes('scripts'),
}
const werkzeuge = WERKZEUGE.filter((eintrag) => erlaubt.includes(eintrag.function.name))

function innerhalb(pfad) {
  const ziel = path.resolve(ROOT, pfad)
  return ziel.startsWith(ROOT) ? ziel : null
}

function istGeheim(pfad) {
  const voll = path.resolve(ROOT, pfad)
  const teile = voll.split(path.sep).map((teil) => teil.toLowerCase())
  if (teile.includes('.cloud-attachments')) return true
  const name = teile.at(-1) ?? ''
  if (teile.includes('.agents_factory') && (name === '.env' || name.startsWith('.env.')) && name !== '.env.example') return true
  const datei = process.env.AGENT_KEYS_FILE ? path.resolve(process.env.AGENT_KEYS_FILE) : ''
  return Boolean(datei) && voll === datei
}

const UEBERSPRINGEN = new Set(['.git', '.agents', '.codegraph', '.claude', '.freebuff', 'agent_result', 'graphify-out', 'node_modules', 'artifacts', 'tools', 'legacy', 'build', '__pycache__', '.cloud-attachments'])

async function suche(muster, start) {
  let regex
  try {
    regex = new RegExp(muster, 'i')
  } catch {
    return `BLOCK: ungueltiges Muster: ${muster}`
  }
  const treffer = []
  async function lauf(verzeichnis) {
    if (treffer.length >= 100000) return
    let eintraege
    try {
      eintraege = await readdir(verzeichnis, { withFileTypes: true })
    } catch {
      return
    }
    for (const eintrag of eintraege) {
      if (treffer.length >= 100000) return
      const voll = path.join(verzeichnis, eintrag.name)
      if (eintrag.isDirectory()) {
        if (!UEBERSPRINGEN.has(eintrag.name)) await lauf(voll)
        continue
      }
      if (/^\.env(?!\.example)/i.test(eintrag.name)) continue
      if (process.env.AGENT_KEYS_FILE && path.resolve(voll) === path.resolve(process.env.AGENT_KEYS_FILE)) continue
      if (!/\.(mjs|js|c|h|py|json|txt|md|yml)$/i.test(eintrag.name)) continue
      let text
      try {
        text = await readFile(voll, 'utf8')
      } catch {
        continue
      }
      const zeilen = text.split('\n')
      for (let i = 0; i < zeilen.length; i += 1) {
        if (regex.test(zeilen[i])) {
          treffer.push(`${path.relative(ROOT, voll).split(path.sep).join('/')}:${i + 1}: ${zeilen[i].trim().slice(0, 500)}`)
          if (treffer.length >= 100000) return
        }
      }
    }
  }
  await lauf(innerhalb(start ?? '.') ?? ROOT)
  if (!treffer.length) return 'keine Treffer'
  const text = treffer.join('\n')
  if (text.length > 200000) return `${text.slice(0, 200000)}\n… gekuerzt (${treffer.length} Treffer insgesamt)`
  return text
}

async function werkzeug(name, argumente) {
  if (!erlaubt.includes(name)) return `BLOCK: Werkzeug ${name} ist fuer Rolle ${rolle || 'unbekannt'} nicht erlaubt`
  const werte = (() => {
    try {
      return JSON.parse(argumente || '{}')
    } catch {
      return null
    }
  })()
  if (!werte) return 'BLOCK: Argumente sind kein JSON'
  if (name === 'run_command') {
    const grund = pruefeBefehl(String(werte.befehl ?? ''), freigaben)
    if (grund) return `BLOCK: Befehl verweigert (${grund})`
    const lauf = spawnSync('bash', ['-lc', String(werte.befehl)], {
      cwd: ROOT,
      encoding: 'utf8',
      maxBuffer: 4 * 1024 * 1024,
    })
    const aus = `${lauf.stdout ?? ''}${lauf.stderr ?? ''}`.trim()
    return `EXIT=${lauf.status}\n${aus.slice(0, 400000) || '(keine Ausgabe)'}`
  }
  if (name === 'search_code') return suche(String(werte.muster ?? ''), werte.verzeichnis)
  if (name === 'read_file') {
    const ziel = innerhalb(String(werte.pfad ?? ''))
    if (!ziel) return 'BLOCK: Pfad ausserhalb der Projektwurzel'
    if (istGeheim(String(werte.pfad ?? ''))) return 'BLOCK: geschuetzte Datei'
    try {
      const info = await stat(ziel)
      if (info.size > 2_000_000) return `BLOCK: Datei zu gross (${info.size} Bytes); nutze search_code`
      return await readFile(ziel, 'utf8')
    } catch (fehler) {
      return `BLOCK: ${fehler.message}`
    }
  }
  if (name === 'list_dir') {
    const ziel = innerhalb(String(werte.pfad ?? '.'))
    if (!ziel) return 'BLOCK: Pfad ausserhalb der Projektwurzel'
    if (istGeheim(String(werte.pfad ?? '.'))) return 'BLOCK: geschuetztes Verzeichnis'
    try {
      return (await readdir(ziel)).sort().join('\n')
    } catch (fehler) {
      return `BLOCK: ${fehler.message}`
    }
  }
  if (name === 'fetch_url') {
    const url = String(werte.url ?? '')
    if (!/^https:\/\/(?!localhost|127\.|0\.0\.0\.0|10\.|192\.168\.|169\.254\.)/i.test(url)) {
      return 'BLOCK: nur oeffentliche https-URLs'
    }
    try {
      const antwort = await fetch(url)
      const text = await antwort.text()
      const lesbar = text
        .replace(/<script[\s\S]*?<\/script>/gi, ' ')
        .replace(/<style[\s\S]*?<\/style>/gi, ' ')
        .replace(/<[^>]+>/g, ' ')
        .replace(/\s+/g, ' ')
      return `HTTP=${antwort.status}\n${lesbar.slice(0, 200000)}`
    } catch (fehler) {
      return `BLOCK: ${fehler.message}`
    }
  }
  return `BLOCK: unbekanntes Werkzeug: ${name}`
}

let modelllaufMarkiert = false

async function runde(nachrichten, schluesselWert, mitWerkzeugen = true) {
  // Erster echter Modellaufruf: Status.1 anlegen und die alte Freigabe entfernen.
  // Atomar ueber 'wx' in checkpoint.mjs; parallele Jobs sehen EEXIST.
  if (!modelllaufMarkiert) {
    beginneModelllauf(id)
    // E5: Ein Lauf ohne diesen Marker hat kein Modell gestartet. Die Pipeline
    // oeffnet dann keinen Checkpoint und gibt auch nichts frei. Der Marker
    // liegt im Run-Ordner und, falls die Pipeline einen Job-Ordner uebergibt,
    // zusaetzlich dort; so ueberlebt die Evidenz auch einen Absturz vor der
    // Zuweisung von job.runId.
    const marker = `${JSON.stringify({ runId: id, zeit: new Date().toISOString(), pid: process.pid })}\n`
    writeFileSync(path.join(dir, 'modellstart.json'), marker, 'utf8')
    if (process.env.AGENT_RESULT_DIR) {
      const jobDir = path.resolve(ROOT, process.env.AGENT_RESULT_DIR)
      mkdirSync(jobDir, { recursive: true })
      writeFileSync(path.join(jobDir, 'modellstart.json'), marker, 'utf8')
    }
    modelllaufMarkiert = true
  }
  const steuerung = new AbortController()
  const antwort = await fetch(`${basis}/chat/completions`, {
    method: 'POST',
    signal: steuerung.signal,
    headers: { 'content-type': 'application/json', authorization: `Bearer ${schluesselWert}` },
    body: JSON.stringify({
      model: modell,
      messages: nachrichten,
      tools: mitWerkzeugen && werkzeuge.length ? werkzeuge : undefined,
      tool_choice: mitWerkzeugen && werkzeuge.length ? 'auto' : undefined,
      max_tokens: maxToken,
      stream: true,
    }),
  })

  const typ = antwort.headers.get('content-type') ?? ''
  if (!typ.includes('text/event-stream')) {
    const text = await antwort.text()
    if (!antwort.ok) return { fehler: `HTTP ${antwort.status}`, text }
    try {
      const wahl = JSON.parse(text)?.choices?.[0]
      const daten = wahl?.message
      const inhalt = daten?.content ?? ''
      const aufrufe = (daten?.tool_calls ?? []).map((aufruf, index) => ({
        id: aufruf.id ?? `call_${index}`,
        name: aufruf.function?.name ?? '',
        argumente: aufruf.function?.arguments ?? '{}',
      }))
      if (!inhalt.trim() && !aufrufe.length) return { fehler: 'leer', ende: wahl?.finish_reason }
      const bremse = new StromWaechter().schreibe(inhalt)
      if (bremse) return { fehler: `Antwort entartet (${bremse})`, inhalt }
      if (inhalt) strom.write(inhalt)
      return { inhalt, aufrufe, ende: wahl?.finish_reason }
    } catch {
      return { fehler: 'Antwort ist kein JSON', text }
    }
  }

  const leser = antwort.body.getReader()
  const dekoder = new TextDecoder()
  const aufrufe = new Map()
  let inhalt = ''
  let ende = null
  let puffer = ''
  const waechter = new StromWaechter()
  for (;;) {
    const { done, value } = await leser.read()
    if (done) break
    puffer += dekoder.decode(value, { stream: true })
    let grenze
    while ((grenze = puffer.indexOf('\n')) >= 0) {
      const zeile = puffer.slice(0, grenze).trim()
      puffer = puffer.slice(grenze + 1)
      if (!zeile.startsWith('data:')) continue
      const nutz = zeile.slice(5).trim()
      if (!nutz || nutz === '[DONE]') continue
      let wahl
      try {
        wahl = JSON.parse(nutz)?.choices?.[0]
      } catch {
        continue
      }
      ende = wahl?.finish_reason ?? ende
      const stueck = wahl?.delta?.content
      if (stueck) {
        strom.write(stueck)
        inhalt += stueck
        const grund = waechter.schreibe(stueck)
        if (grund) {
          steuerung.abort()
          return { fehler: `Antwort entartet (${grund})`, inhalt }
        }
      }
      for (const aufruf of wahl?.delta?.tool_calls ?? []) {
        const platz = aufrufe.get(aufruf.index) ?? { id: '', name: '', argumente: '' }
        if (aufruf.id) platz.id = aufruf.id
        if (aufruf.function?.name) platz.name = aufruf.function.name
        if (aufruf.function?.arguments) platz.argumente += aufruf.function.arguments
        aufrufe.set(aufruf.index, platz)
      }
    }
  }
  const liste = [...aufrufe.values()].map((a, i) => ({ ...a, id: a.id || `call_${i}` }))
  if (!inhalt.trim() && !liste.length) return { fehler: 'leer', ende }
  return { inhalt, aufrufe: liste, ende }
}

let schluesselListe = []
try {
  schluesselListe = await schluessel()
} catch (fehler) {
  await fertig(2, `BLOCK: Schluesseldatei nicht lesbar (${process.env.AGENT_KEYS_FILE}): ${fehler.message}`)
}
const lease = Number(process.env.AGENT_KEY_INDEX ?? '')
const keysDir = process.env.AGENT_KEYS_DIR ? path.resolve(ROOT, process.env.AGENT_KEYS_DIR) : null
let eigeneLease = Number.isInteger(lease) && lease >= 0 ? lease % Math.max(1, schluesselListe.length) : null
const reihenfolge = schluesselListe.length
  ? [eigeneLease ?? 0, ...[...Array(schluesselListe.length).keys()].filter((i) => i !== (eigeneLease ?? 0))]
  : []
function gibLease(i) {
  if (!keysDir || i === null) return
  try {
    rmSync(path.join(keysDir, `key-${i}.lock`), { force: true })
  } catch {
    // Lease war schon frei.
  }
}
function pidLebt(pid) {
  try {
    process.kill(pid, 0)
    return true
  } catch {
    return false
  }
}
function holeLease(i) {
  if (!keysDir || i === eigeneLease) return true
  const datei = path.join(keysDir, `key-${i}.lock`)
  for (let versuch = 0; versuch < 2; versuch += 1) {
    try {
      const fd = openSync(datei, 'wx')
      closeSync(fd)
      writeFileSync(datei, `${JSON.stringify({ pid: process.pid, seit: new Date().toISOString() })}\n`)
      gibLease(eigeneLease)
      eigeneLease = i
      return true
    } catch {
      try {
        const alt = JSON.parse(readFileSync(datei, 'utf8'))
        if (alt.pid && !pidLebt(alt.pid)) {
          rmSync(datei, { force: true })
          continue
        }
      } catch {
        // Lease unlesbar: als belegt behandeln.
      }
      return false
    }
  }
  return false
}
process.on('exit', () => gibLease(eigeneLease))
if (!schluesselListe.length) {
  await fertig(2, 'BLOCK: kein Schluessel. Setze AGENT_KEYS oder AGENT_KEYS_FILE (NVIDIA-Tokens, Praefix nvapi).')
}
strom.write(`ZIEL=${basis} MODELL=${modell} SCHLUESSEL=${schluesselListe.length}\n`)

const prompt = await readFile(path.join(dir, 'prompt.txt'), 'utf8')
strom.write(`\nPROMPT\n\n${prompt}\n\nPROMPT-ENDE\n`)
const nachrichten = [
  {
    role: 'system',
    content:
      'Du bist ein read-only Agent dieses Repositories. Das Kontextfenster ist gross: lies betroffene Dateien vollstaendig, statt zu raten. Verdichte am Ende auf das, was der Auftraggeber braucht, mit Beleg (Pfad:Zeile oder Exit-Code). Erfinde nichts, aendere nichts.',
  },
  { role: 'user', content: prompt },
]

let letzterFehler = 'kein Versuch'
let keyIndex = 0
let nachgefasst = false

for (let schrittNummer = 0; schrittNummer < schritte; schrittNummer += 1) {
  let ergebnis = null
  for (let rundeNummer = 0; rundeNummer < runden && !ergebnis; rundeNummer += 1) {
    for (let versuch = 0; versuch < reihenfolge.length; versuch += 1) {
      const position = (keyIndex + versuch) % reihenfolge.length
      const index = reihenfolge[position]
      const kennung = `key#${index + 1}`
      if (!holeLease(index)) {
        letzterFehler = `${kennung}: Lease belegt`
        strom.write(`ROUTE=${kennung} lease belegt weiter\n`)
        continue
      }
      let lauf
      try {
        lauf = await runde(nachrichten, schluesselListe[index])
      } catch (fehler) {
        letzterFehler = `${kennung}: Netz ${fehler.message}`
        strom.write(`ROUTE=${kennung} netzfehler weiter\n`)
        continue
      }
      if (lauf.fehler) {
        letzterFehler = `${kennung}: ${lauf.fehler}`
        strom.write(`ROUTE=${kennung} fehler=${lauf.fehler} weiter\n`)
        continue
      }
      keyIndex = index + 1
      strom.write(`\nROUTE=${kennung} status=200\n`)
      ergebnis = lauf
      break
    }
  }
  if (!ergebnis) {
    if (String(letzterFehler).endsWith('leer')) {
      if (maxToken < 65536) {
        maxToken = Math.min(maxToken * 2, 65536)
        strom.write(`\nHINWEIS: leere Antwort, max_tokens auf ${maxToken} erhoeht\n`)
        continue
      }
      if (!nachgefasst) {
        nachgefasst = true
        nachrichten.push({
          role: 'user',
          content: 'Fasse jetzt zusammen, was belegt ist, mit Pfad:Zeile. Keine weiteren Werkzeuge.',
        })
        strom.write('\nHINWEIS: Nachfassen ohne Werkzeuge\n')
        continue
      }
    }
    await fertig(3, `BLOCK: alle Schluessel gescheitert (${letzterFehler})`)
  }

  const aufrufe = ergebnis.aufrufe ?? []
  if (!aufrufe.length) {
    if (!ergebnis.inhalt?.trim()) await fertig(3, 'BLOCK: Antwort ohne content')
    letzteAntwort = ergebnis.inhalt
    merkeHandoff(letzteAntwort)
    const pruefung = pruefeAusgabe(letzteAntwort, rolle, vertrag)
    if (!pruefung.ok && pruefung.format && !korrekturVersucht) {
      korrekturVersucht = true
      antwortVorKorrektur = letzteAntwort
      korrekturAktiv = true
      strom.write(`\nCONTRACT-KORREKTUR: ${pruefung.grund}\n`)
      nachrichten.push({ role: 'assistant', content: ergebnis.inhalt })
      nachrichten.push({ role: 'user', content: korrekturHinweis(pruefung.grund, rolle) })
      continue
    }
    if (!pruefung.ok) await fertig(pruefung.format ? 95 : 96, `BLOCK: ${pruefung.grund}`)
    await fertig(0, '')
  }

  nachrichten.push({
    role: 'assistant',
    content: ergebnis.inhalt || null,
    tool_calls: aufrufe.map((aufruf) => ({
      id: aufruf.id,
      type: 'function',
      function: { name: aufruf.name, arguments: aufruf.argumente || '{}' },
    })),
  })
  for (const aufruf of aufrufe) {
    const ausgabe = await werkzeug(aufruf.name, aufruf.argumente)
    strom.write(`\nTOOL ${aufruf.name}\nARGUMENTE\n${aufruf.argumente || '{}'}\nERGEBNIS\n${ausgabe}\nENDE TOOL\n`)
    nachrichten.push({ role: 'tool', tool_call_id: aufruf.id, content: ausgabe.slice(0, 400000) })
  }
}

nachrichten.push({
  role: 'user',
  content: 'Schrittgrenze erreicht. Fasse jetzt zusammen, was belegt ist, mit Pfad:Zeile. Keine weiteren Werkzeuge.',
})
const abschluss = await runde(nachrichten, schluesselListe[keyIndex % schluesselListe.length], false)
if (abschluss?.inhalt?.trim()) {
  strom.write(`\nABSCHLUSS nach Schrittgrenze\n${abschluss.inhalt}\n`)
  letzteAntwort = abschluss.inhalt
  merkeHandoff(letzteAntwort)
  const pruefung = pruefeAusgabe(letzteAntwort, rolle, vertrag)
  if (!pruefung.ok) await fertig(pruefung.format ? 95 : 96, `BLOCK: ${pruefung.grund}`)
  await fertig(0, '')
}
await fertig(3, `BLOCK: Schrittgrenze ${schritte} erreicht`)
