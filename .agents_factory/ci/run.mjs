// Füllt eine Rollenvorlage, startet einen Lauf und schreibt das Protokoll nach artifacts/agents.
import { spawn, spawnSync } from 'node:child_process'
import { randomUUID } from 'node:crypto'
import { appendFileSync } from 'node:fs'
import { mkdir, readFile, rm, writeFile, access } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { tmpdir } from 'node:os'
import { pruefeBefehl } from './guard.mjs'
import { COMMIT_OK, STATUS0, STATUS1, installiereHooks } from './checkpoint.mjs'
import { hatWerkzeuge, rollenFehler, rollenStand } from './tools.mjs'
import { startGrund } from './board-gate.mjs'
import { accessSync, constants as fsKonstanten } from 'node:fs'
import { ladeEnv } from './env.mjs'
import { stamp } from './util.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
ladeEnv()
const BASE = path.join(ROOT, '.agents_factory')
const JOBS = path.join(BASE, 'jobs')
const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')
const PLATZHALTER = /\{\{([a-zA-Z0-9_]+)\}\}/g
// Fail-closed: ein kaputter Rollenkopf darf keinen Prompt erzeugen.
const rollenKaputt = rollenFehler()
if (rollenKaputt.length) {
  console.error(`ROLLEN: BLOCK ${rollenKaputt.join('; ')}`)
  process.exit(2)
}
process.stdout.on('error', (fehler) => {
  if (fehler.code === 'EPIPE') process.exit(0)
})

function blocke(text) {
  console.log(`BLOCK: ${text}`)
  return 2
}

function findeCli(name) {
  for (const dir of String(process.env.PATH ?? '').split(path.delimiter)) {
    if (!dir) continue
    try {
      accessSync(path.join(dir, name), fsKonstanten.X_OK)
      return path.join(dir, name)
    } catch {
      // naechster Pfad
    }
  }
  return null
}

function args(argv) {
  const opt = { set: {}, env: {}, mode: 'llm', role: null, payload: null, kontext: '', korrektur: '', freigaben: [], init: false, backend: 'llm' }
  // Ein Backend ist eine Austauschstelle, keine Option zum Selbstbauen: der
  // Ergebnisvertrag (exit.json, result.md) muss fuer jedes Backend gelten.
  for (let i = 0; i < argv.length; i += 1) {
    const a = argv[i]
    if (a === '--init') opt.init = true
    else if (a === '--role') opt.role = argv[++i]
    else if (a === '--mode') opt.mode = argv[++i]
    else if (a === '--payload') opt.payload = argv[++i]
    else if (a === '--set') {
      const [k, ...rest] = String(argv[++i]).split('=')
      opt.set[k] = rest.join('=')
    } else if (a === '--env') {
      const [k, ...rest] = String(argv[++i]).split('=')
      opt.env[k] = rest.join('=')
    } else if (a === '--freigabe') {
      opt.freigaben = String(argv[++i] ?? '').split(',').map((x) => x.trim()).filter(Boolean)
    } else if (a === '--backend') {
      opt.backend = String(argv[++i] ?? '').trim()
    } else return { fehler: `Unbekannte Option: ${a}` }
  }
  return opt
}

const felderVon = (text) => [...new Set([...text.matchAll(PLATZHALTER)].map((m) => m[1]))]
// Ein Leser: der Stand aus ci/rollen.mjs. Kein zweites readFileSync auf roles/.
const rollenText = (rolle) => {
  const text = rollenStand().texte.get(rolle)
  if (typeof text !== 'string') throw new Error(`Rolle ${rolle} hat keinen Rollentext`)
  return text
}
const schreibeJson = (ziel, wert) => writeFile(ziel, `${JSON.stringify(wert, null, 2)}\n`, 'utf8')
// Vorlagen behalten ihre Zeilenenden: sonst zeigt git status nach jedem Lauf
// scheinbar geaenderte Jobdateien, deren Diff leer ist.
const schreibeJsonMitEol = async (ziel, wert) => {
  let eol = '\n'
  try {
    eol = (await readFile(ziel, 'utf8')).includes('\r\n') ? '\r\n' : '\n'
  } catch {
    eol = '\n'
  }
  await writeFile(ziel, `${JSON.stringify(wert, null, 2)}\n`.replace(/\n/g, eol), 'utf8')
}
const gibtEs = async (p) => access(p).then(() => true, () => false)

async function init() {
  await mkdir(JOBS, { recursive: true })
  for (const rolle of [...rollenStand().texte.keys()].sort()) {
    const ziel = path.join(JOBS, `${rolle}.json`)
    if (await gibtEs(ziel)) {
      const vorhanden = JSON.parse(await readFile(ziel, 'utf8'))
      const noetig = felderVon(rollenText(rolle))
      const fehlend = noetig.filter((k) => !(k in (vorhanden.felder ?? {})))
      if (!fehlend.length) {
        console.log(`vorhanden: ${rolle}`)
        continue
      }
      await schreibeJson(ziel, {
        ...vorhanden,
        felder: { ...vorhanden.felder, ...Object.fromEntries(fehlend.map((k) => [k, ''])) },
      })
      console.log(`ergaenzt: ${rolle} (${fehlend.join(', ')})`)
      continue
    }
    const felder = Object.fromEntries(felderVon(rollenText(rolle)).map((k) => [k, '']))
    await schreibeJson(ziel, {
      rolle,
      hinweis: `Felder füllen, dann: node .agents_factory/ci/run.mjs --role ${rolle}`,
      felder,
    })
    console.log(`angelegt: ${rolle} (${Object.keys(felder).join(', ')})`)
  }
  // Die bestehende Einrichtung aktiviert auch die Checkpoint-Hooks.
  const hooks = installiereHooks()
  console.log(`hooks: ${hooks.aktiv ? 'aktiv' : 'NICHT AKTIV'} (${hooks.hooks.join(', ')})${hooks.fehler ? ` - ${hooks.fehler}` : ''}`)
  // Frischer Klon: ohne Freigabe waere jeder Commit blockiert, und niemand duerfte sie anlegen.
  if ((await gibtEs(STATUS0)) && !(await gibtEs(STATUS1)) && !(await gibtEs(COMMIT_OK))) {
    await writeFile(COMMIT_OK, '', 'utf8')
    console.log('freigabe: COMMIT.OK leer angelegt (kein offener Modelllauf)')
  }
  return 0
}

function starte(befehl, argumente) {
  const synchron = process.env.AGENT_SYNC === '1'
  const kind = spawn(befehl, argumente.argv, {
    cwd: ROOT,
    detached: !synchron,
    stdio: 'ignore',
    env: { ...process.env, ...(argumente.env ?? {}), AGENT_RUN: argumente.id },
  })
  kind.on('error', (fehler) => {
    appendFileSync(
      path.join(ROOT, 'artifacts', 'agents', 'spawn-fehler.log'),
      `${new Date().toISOString()} ${argumente.id}: ${fehler.message}\n`,
    )
  })
  if (!synchron) kind.unref()
  return kind
}

async function start(opt) {
  if (opt.fehler) return blocke(opt.fehler)
  let payloadDaten = null
  if (opt.payload) {
    let nutzlast
    try {
      nutzlast = JSON.parse(await readFile(path.resolve(ROOT, opt.payload), 'utf8'))
    } catch (fehler) {
      return blocke(`Payload nicht lesbar: ${opt.payload} (${fehler.message})`)
    }
    payloadDaten = nutzlast
    opt.role = nutzlast.rolle ?? opt.role
    opt.mode = nutzlast.modus ?? opt.mode
    opt.set = { ...(nutzlast.felder ?? {}), ...opt.set }
    opt.kontext = String(nutzlast.kontext ?? '')
    opt.korrektur = String(nutzlast.korrektur ?? '')
    opt.freigaben = Array.isArray(nutzlast.freigaben) ? nutzlast.freigaben.map(String) : []
  }
  const unbekannteFreigaben = opt.freigaben.filter((x) => x !== 'tests' && x !== 'scripts')
  if (unbekannteFreigaben.length) return blocke(`Unbekannte Freigabe: ${unbekannteFreigaben.join(', ')}`)
  if (!opt.role) return blocke('--role fehlt (oder --init)')
  if (!['check', 'dry', 'llm'].includes(opt.mode)) return blocke(`Unbekannter Modus: ${opt.mode} (check, dry, llm)`)
  const jobPfad = path.join(JOBS, `${opt.role}.json`)
  if (!(await gibtEs(jobPfad))) return blocke(`Keine Auftragsvorlage: ${jobPfad}; erst node .agents_factory/ci/run.mjs --init`)
  const job = JSON.parse(await readFile(jobPfad, 'utf8'))
  const felder = { ...job.felder, ...opt.set }
  const rohVorlage = rollenStand().texte.get(opt.role)
  if (typeof rohVorlage !== 'string') return blocke(`Rolle ${opt.role} hat keinen Rollentext`)
  const skillPfade = [...rohVorlage.matchAll(/^SKILLS:\s*(.+)$/gm)]
    .flatMap((treffer) => treffer[1].split(',').map((p) => p.trim()).filter(Boolean))
  const skillTexte = []
  for (const skillPfad of skillPfade) {
    const absolut = path.resolve(ROOT, skillPfad)
    if (!absolut.startsWith(ROOT)) return blocke(`Skill ausserhalb des Baums: ${skillPfad}`)
    try {
      skillTexte.push(`# Skill: ${skillPfad}\n\n${await readFile(absolut, 'utf8')}`)
    } catch (fehler) {
      return blocke(`Skill nicht lesbar: ${skillPfad} (${fehler.message})`)
    }
  }
  const vorlage = rohVorlage.replace(/^(SKILLS|HANDOFF|ZIEL|WERKZEUGE):.*$/gm, '').trimStart()
  const skillBlock = skillTexte.join('\n\n')
  const hatSkillPlatzhalter = vorlage.includes('{{"Skillinhalt"}}')
  const freigabeText = opt.freigaben.length
    ? `Fuer diesen Job hat der Main-Agent ausdruecklich freigegeben: ${opt.freigaben.join(', ')}. Nutze nur diese Freigaben, leite keine weiteren ab und starte keine Hintergrundprozesse.`
    : 'Ohne ausdrueckliche Main-Freigabe sind Tests, Testrunner, Builds, Skripte und Hintergrundprozesse verboten. Terminalbefehle sind nur fuer read-only Inspektion erlaubt.'
  const zusatz = [
    opt.kontext ? `## Handoff-Kontext\n\n${opt.kontext}` : '',
    opt.korrektur ? `## Korrektur des Ausgabeformats\n\n${opt.korrektur}` : '',
    hatWerkzeuge(opt.role)
      ? `## Zwingende Prozess- und Skriptgrenze\n\nDu darfst das Terminal nutzen, aber keine Tests und keine Skripte ausfuehren, ausser der Main-Agent fordert es fuer diesen Job ausdruecklich an. ${freigabeText} Keine eigenmaechtigen Prozesse, keine Hintergrundjobs, keine Queue- oder Runtime-Aufrufe. Ein Verstoss wird von der Runtime blockiert.`
      : '## Keine Werkzeuge\n\nDiese Rolle hat keine Werkzeuge. Du liest und schreibst nichts, rufst kein Terminal auf und erzeugst keine Tool-Aufrufe, keine `invoke`- oder XML-Bloecke und keine Werkzeugnamen als Ausgabe. Antworte ausschliesslich im geforderten Ausgabeformat.',
    '## Pflicht bei Bedarf: Handoff\n\nWenn du einen Folgeagenten brauchst, gib als eigene Zeile genau `HANDOFF {"rolle":"zielrolle","modus":"llm","felder":{...},"kontext":"nur die benoetigten Belege, Einschraenkungen und Vorgaengerergebnisse"}` aus. Die Runtime validiert und startet den Job; du startest niemals selbst einen Agenten. Ohne Bedarf keine HANDOFF-Zeile.',
  ]
  const noetig = felderVon(vorlage)
  const rollenText = vorlage.replace(PLATZHALTER, (_, k) => String(felder[k] ?? ''))
  const vorlageMitSkills = hatSkillPlatzhalter ? rollenText.replaceAll('{{"Skillinhalt"}}', skillBlock) : rollenText
  const leer = noetig.filter((k) => !String(felder[k] ?? '').trim())
  if (leer.length) return blocke(`Leere Pflichtfelder: ${leer.join(', ')}`)

  // Board-Grenze: ein Start ohne geclaimte Aufgabe ist ein Start ohne Auftrag.
  // Trockenlaeufe schreiben nichts und bleiben frei, alles andere braucht den Task.
  let boardId = null
  if (opt.mode !== 'dry') {
    const grenze = startGrund(opt.role)
    if (!grenze.ok) return blocke(grenze.grund)
    boardId = grenze.aufgabe.id
  }

  if (opt.mode === 'llm' && opt.backend !== 'llm') {
    if (opt.backend === 'freebuff') {
      const cli = findeCli('freebuff')
      if (!cli) return blocke('Backend freebuff: kein freebuff im PATH; ein Lauf ohne CLI waere ein leerer Lauf')
      return blocke(`Backend freebuff: ${cli} gefunden, aber der Aufrufvertrag (Prompt, exit.json, result.md) ist im Baum nicht definiert; erst Vertrag festlegen, dann sperren aufheben`)
    }
    return blocke(`Unbekanntes Backend: ${opt.backend} (llm, freebuff)`)
  }

  const befehl = String(felder.befehl ?? '')
  if (opt.mode === 'check' && befehl) {
    const grund = pruefeBefehl(befehl, {
      tests: opt.freigaben.includes('tests'),
      scripts: opt.freigaben.includes('scripts'),
    })
    if (grund) return blocke(`Befehl verweigert (${grund}): ${befehl}`)
  }

  if (!opt.payload && (opt.mode === 'llm' || opt.mode === 'check')) {
    const planDatei = path.join(tmpdir(), `agent-${randomUUID()}.json`)
    await writeFile(
      planDatei,
      `${JSON.stringify({ name: `single-${opt.role}`, jobs: [{ rolle: opt.role, modus: opt.mode, felder, freigaben: opt.freigaben, env: opt.env ?? {} }] }, null, 2)}\n`,
      'utf8',
    )
    const argumente = [path.join(BASE, 'ci', 'pipeline.mjs'), '--plan', planDatei]
    const lauf = spawnSync(process.execPath, argumente, { cwd: ROOT, encoding: 'utf8' })
    await rm(planDatei, { force: true })
    process.stdout.write(lauf.stdout ?? '')
    process.stderr.write(lauf.stderr ?? '')
    console.log('DIREKT_UEBER_RUNTIME=1')
    return lauf.status ?? 1
  }

  const id = `${stamp()}-${opt.role}-${randomUUID().slice(0, 6)}`
  const dir = path.join(RUNS, id)
  await mkdir(dir, { recursive: true })
  const prompt = [
    ...(hatSkillPlatzhalter ? [] : [skillBlock]),
    ...zusatz,
    vorlageMitSkills,
  ]
    .filter(Boolean)
    .join('\n\n')
  const relativ = path.posix.join('artifacts', 'agents', 'runs', id)
  await writeFile(path.join(dir, 'prompt.txt'), prompt, 'utf8')
  const jobDaten = {
    rolle: opt.role,
    ...(boardId ? { board: { id: boardId } } : {}),
    modus: opt.mode,
    felder,
    skills: skillPfade,
    freigaben: opt.freigaben,
    ...(payloadDaten
      ? {
          kontext: opt.kontext,
          kontextQuelle: payloadDaten.kontextQuelle ?? (opt.kontext ? 'handoff' : ''),
          herkunft: payloadDaten.herkunft ?? null,
          dependsOn: payloadDaten.dependsOn ?? [],
          kette: payloadDaten.kette ?? [],
          flach: payloadDaten.flach ?? false,
          contract: payloadDaten.contract ?? { path: '.agents_factory/contracts/output.json', version: 1 },
        }
      : {}),
  }
  await schreibeJson(path.join(dir, 'job.json'), jobDaten)
  await schreibeJson(path.join(dir, 'meta.json'), {
    id,
    rolle: opt.role,
    ...(boardId ? { board: { id: boardId } } : {}),
    modus: opt.mode,
    skills: skillPfade,
    freigaben: opt.freigaben,
    ...(payloadDaten
      ? {
          contract: payloadDaten.contract ?? { path: '.agents_factory/contracts/output.json', version: 1 },
          herkunft: payloadDaten.herkunft ?? null,
          kette: payloadDaten.kette ?? [],
        }
      : {}),
    gestartet: new Date().toISOString(),
    felder,
  })
  await schreibeJsonMitEol(jobPfad, {
    ...job,
    felder: Object.fromEntries(Object.keys(job.felder ?? {}).map((k) => [k, ''])),
  })

  if (opt.mode === 'dry') {
    await schreibeJson(path.join(dir, 'exit.json'), { exit: 0, beendet: new Date().toISOString(), trocken: true })
  } else if (opt.mode === 'llm') {
    const env = {
      // Die Pipeline uebergibt den Job-Ordner; direkte Aufrufe behalten den
      // bisherigen Run-Ordner. Der Modellstart-Marker landet damit dort, wo
      // die Pipeline ihn auch nach einem Absturz findet.
      AGENT_RESULT_DIR: process.env.AGENT_RESULT_DIR || path.join('.agents_factory', 'agent_result', id),
      AGENT_KEYS_DIR: path.relative(ROOT, path.join(BASE, 'keys')),
      // Der Abschluss schreibt in genau diese Aufgabe; ohne ID schreibt er nicht.
      AGENT_BOARD_ID: boardId ?? '',
      ...(opt.env ?? {}),
    }
    const kind = starte(process.execPath, { id, env, argv: [path.join(BASE, 'ci', 'llm.mjs'), id] })
    await schreibeJson(path.join(dir, 'pid.json'), { pid: kind.pid })
    if (process.env.AGENT_SYNC === '1') await new Promise((fertig) => kind.on('close', fertig))
  } else if (opt.mode === 'check') {
    if (!befehl) return blocke(`Modus check braucht das Feld befehl`)
    const befehlLog = befehl.replace(/\r?\n/g, ' ').replace(/'/g, "'\\''")
    const skript = [
      '#!/usr/bin/env bash',
      'exec >> "$2" 2>&1',
      `printf 'BEFEHL: %s\\n' '${befehlLog}'`,
      'KIT="$PWD/tools/w64devkit/bin"',
      'if command -v cygpath >/dev/null 2>&1; then',
      '  NEU="$(cygpath -u "$KIT")"',
      '  REST="$PATH"',
      '  while [ -n "$REST" ]; do',
      '    TEIL="${REST%%;*}"',
      '    if [ "$TEIL" = "$REST" ]; then REST=""; else REST="${REST#*;}"; fi',
      '    [ -n "$TEIL" ] && NEU="$NEU:$(cygpath -u "$TEIL" 2>/dev/null || printf "%s" "$TEIL")"',
      '  done',
      '  export PATH="$NEU"',
      'else',
      '  export PATH="$KIT:$PATH"',
      'fi',
      befehl,
      'code=$?',
      `node .agents_factory/ci/publish-check.mjs ${JSON.stringify(opt.role)} ${JSON.stringify(id)} "$code" || true`,
      'printf \'{"exit":%d,"beendet":"%s"}\\n\' "$code" "$(date -Iseconds)" > "$1"',
      'if [ -n "$AGENT_RESULT_DIR" ]; then',
      `  printf '{"exit":%d,"runId":"${id}","beendet":"%s"}\\n' "$code" "$(date -Iseconds)" > "$AGENT_RESULT_DIR/exit.json"`,
      'fi',
      'exit "$code"',
      '',
    ].join('\n')
    await writeFile(path.join(dir, 'check.sh'), skript, 'utf8')
    const kind = starte('bash', {
      id,
      env: { AGENT_RESULT_DIR: path.join('.agents_factory', 'agent_result', id), ...(opt.env ?? {}) },
      argv: [
        path.posix.join(relativ, 'check.sh'),
        path.posix.join(relativ, 'exit.json'),
        path.posix.join(relativ, 'run.log'),
      ],
    })
    await schreibeJson(path.join(dir, 'pid.json'), { pid: kind.pid })
    if (process.env.AGENT_SYNC === '1') await new Promise((fertig) => kind.on('close', fertig))
  }

  console.log(`RUN=${id}`)
  console.log(`MODUS=${opt.mode}`)
  console.log(`PROMPT=${relativ}/prompt.txt`)
  console.log(`LOG=${relativ}/run.log`)
  console.log(`AUFTRAG_ZURUECKGESETZT=.agents_factory/jobs/${opt.role}.json`)
  return 0
}

const opt = args(process.argv.slice(2))
process.exitCode = opt.init ? await init() : await start(opt)
