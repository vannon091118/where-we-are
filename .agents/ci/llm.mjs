// Ein Lauf ohne Freebuff: Prompt, Key-Routing, read-only Werkzeuge, ein Protokoll.
import { createWriteStream } from 'node:fs'
import { closeSync, openSync, readFileSync, rmSync, writeFileSync } from 'node:fs'
import { mkdir, readdir, readFile, rename, rm, stat, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { pruefeBefehl } from './guard.mjs'
import { ladeEnv, schluessel } from './env.mjs'
import { spawnSync } from 'node:child_process'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
ladeEnv()
const id = process.argv[2]
if (!id) {
  console.error('BLOCK: Lauf-ID fehlt')
  process.exit(2)
}

const dir = path.join(ROOT, 'artifacts', 'agents', 'runs', id)
const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')
const strom = createWriteStream(path.join(dir, 'run.log'), { flags: 'a' })
const basis = (process.env.AGENT_BASE_URL || 'https://integrate.api.nvidia.com/v1').replace(/\/$/, '')
const modell = process.env.AGENT_MODEL || 'nvidia/nemotron-3.5-super-vl-120b-a12b'
let maxToken = Number(process.env.AGENT_MAX_TOKENS || '32768')
const runden = Number(process.env.AGENT_ROUNDS || '2')
const schritte = Number(process.env.AGENT_STEPS || '64')

const ruhe = (ms) => new Promise((warte) => setTimeout(warte, ms))

let letzteAntwort = ''

async function veroeffentliche() {
  if (!letzteAntwort.trim()) return
  const aus = process.env.AGENT_RESULT_DIR
    ? path.resolve(ROOT, process.env.AGENT_RESULT_DIR)
    : path.join(ROOT, '.agents', 'agent_result', id)
  if (!aus) {
    const laeufe = await readdir(RUNS).catch(() => [])
    if (laeufe.filter((n) => n.includes(`-${rolle}-`)).sort().at(-1) !== id) return
  }
  const ziel = aus ?? path.join(ROOT, '.agents', 'agent_result', rolle || 'unbekannt')
  const tmp = `${ziel}.tmp-${id}`
  const schreibZiel = aus ?? tmp
  await mkdir(schreibZiel, { recursive: true })
  await writeFile(path.join(schreibZiel, 'ergebnis.md'), `# ${rolle} — ${id}\n\n${letzteAntwort}\n`, 'utf8')
  await writeFile(
    path.join(schreibZiel, 'meta.json'),
    `${JSON.stringify({ rolle, id, modell, beendet: new Date().toISOString(), exit: 0 }, null, 2)}\n`,
    'utf8',
  )
  try {
    const auftrag = JSON.parse(await readFile(path.join(dir, 'job.json'), 'utf8'))
    const prompt = await readFile(path.join(dir, 'prompt.txt'), 'utf8')
    await writeFile(
      path.join(schreibZiel, 'auftrag.json'),
      `${JSON.stringify({ rolle, id, felder: auftrag.felder, prompt }, null, 2)}\n`,
      'utf8',
    )
  } catch {
    // Auftrag fehlt: Ergebnis bleibt lesbar.
  }
  try {
    await writeFile(path.join(schreibZiel, 'run.log'), await readFile(path.join(dir, 'run.log'), 'utf8'))
  } catch {
    // Protokoll fehlt: Ergebnis bleibt trotzdem nutzbar.
  }
  if (!aus) {
    await rm(ziel, { recursive: true, force: true })
    await rename(tmp, ziel)
  }
}

async function fertig(code, text) {
  if (text) await new Promise((f) => strom.write(`${text}\n`, f))
  await new Promise((f) => strom.end(f))
  if (code === 0) await veroeffentliche()
  await writeFile(
    path.join(dir, 'exit.json'),
    `${JSON.stringify({ exit: code, beendet: new Date().toISOString() })}\n`,
    'utf8',
  )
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

const WERKZEUG_SETS = {
  basher: ['run_command'],
  preflight: ['run_command'],
  gate: ['run_command'],
  'code-searcher': ['search_code', 'read_file'],
  'file-picker': ['list_dir', 'search_code', 'read_file'],
  kontext: ['list_dir', 'read_file', 'search_code'],
  'code-researcher': ['search_code', 'read_file'],
  thinker: [],
  editor: ['read_file', 'search_code', 'list_dir'],
}

let rolle = ''
try {
  rolle = JSON.parse(await readFile(path.join(dir, 'job.json'), 'utf8')).rolle ?? ''
} catch {
  rolle = ''
}
const erlaubt = WERKZEUG_SETS[rolle] ?? ['list_dir', 'read_file', 'search_code']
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
  if (teile.includes('.agents') && (name === '.env' || name.startsWith('.env.')) && name !== '.env.example') return true
  const datei = process.env.AGENT_KEYS_FILE ? path.resolve(process.env.AGENT_KEYS_FILE) : ''
  return Boolean(datei) && voll === datei
}

const UEBERSPRINGEN = new Set(['.git', 'node_modules', 'artifacts', 'tools', 'legacy', 'build', '__pycache__', '.cloud-attachments'])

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
    const grund = pruefeBefehl(String(werte.befehl ?? ''))
    if (grund) return `BLOCK: Befehl verweigert (${grund})`
    const lauf = spawnSync('bash', ['-lc', String(werte.befehl)], {
      cwd: ROOT,
      encoding: 'utf8',
      timeout: 120_000,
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
      const antwort = await fetch(url, { signal: AbortSignal.timeout(30_000) })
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

async function runde(nachrichten, schluesselWert, mitWerkzeugen = true) {
  const antwort = await fetch(`${basis}/chat/completions`, {
    method: 'POST',
    headers: { 'content-type': 'application/json', authorization: `Bearer ${schluesselWert}` },
    body: JSON.stringify({
      model: modell,
      messages: nachrichten,
      tools: mitWerkzeugen && werkzeuge.length ? werkzeuge : undefined,
      tool_choice: mitWerkzeugen && werkzeuge.length ? 'auto' : undefined,
      max_tokens: maxToken,
      stream: true,
    }),
    signal: AbortSignal.timeout(240_000),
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
        await ruhe(600 * (rundeNummer + 1))
        continue
      }
      if (lauf.fehler) {
        letzterFehler = `${kennung}: ${lauf.fehler}`
        const gedrosselt = /429|rate|limit/i.test(lauf.fehler)
        strom.write(`ROUTE=${kennung} fehler=${lauf.fehler} ${gedrosselt ? 'keywechsel' : 'weiter'}\n`)
        if (!gedrosselt) await ruhe(900 * (rundeNummer + 1))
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
    strom.write(`\nTOOL ${aufruf.name} ${(aufruf.argumente || '').slice(0, 300)}\nERGEBNIS ${ausgabe.slice(0, 1500)}\n`)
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
  await fertig(0, '')
}
await fertig(3, `BLOCK: Schrittgrenze ${schritte} erreicht`)
