// Füllt eine Rollenvorlage, startet einen Lauf und schreibt das Protokoll nach artifacts/agents.
import { spawn, spawnSync } from 'node:child_process'
import { randomUUID } from 'node:crypto'
import { appendFileSync, existsSync } from 'node:fs'
import { mkdir, readdir, readFile, rm, stat, writeFile, access } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { pruefeBefehl } from './guard.mjs'
import { ladeEnv } from './env.mjs'
import { TOKEN_TEST } from './secret-pattern.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..')
ladeEnv()
const BASE = path.join(ROOT, '.agents')
const ROLES = path.join(BASE, 'roles')
const JOBS = path.join(BASE, 'jobs')
const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')
const PLATZHALTER = /\{\{([a-zA-Z0-9_]+)\}\}/g
let letzterLauf = null
process.stdout.on('error', (fehler) => {
  if (fehler.code === 'EPIPE') process.exit(0)
})

function blocke(text) {
  console.log(`BLOCK: ${text}`)
  return 2
}

function args(argv) {
  const opt = { set: {}, env: {}, mode: 'llm', role: null, init: false, wait: false, timeout: 600 }
  for (let i = 0; i < argv.length; i += 1) {
    const a = argv[i]
    if (a === '--init') opt.init = true
    else if (a === '--self-test') opt.selfTest = true
    else if (a === '--role') opt.role = argv[++i]
    else if (a === '--mode') opt.mode = argv[++i]
    else if (a === '--wait') opt.wait = true
    else if (a === '--timeout') opt.timeout = Number(argv[++i])
    else if (a === '--set') {
      const [k, ...rest] = String(argv[++i]).split('=')
      opt.set[k] = rest.join('=')
    } else if (a === '--env') {
      const [k, ...rest] = String(argv[++i]).split('=')
      opt.env[k] = rest.join('=')
    } else return { fehler: `Unbekannte Option: ${a}` }
  }
  return opt
}

const felderVon = (text) => [...new Set([...text.matchAll(PLATZHALTER)].map((m) => m[1]))]
const schreibeJson = (ziel, wert) => writeFile(ziel, `${JSON.stringify(wert, null, 2)}\n`, 'utf8')
const stamp = () => new Date().toISOString().replace(/[:.]/g, '-').slice(0, 19)
const gibtEs = async (p) => access(p).then(() => true, () => false)

async function init() {
  await mkdir(JOBS, { recursive: true })
  const dateien = (await readdir(ROLES)).filter((n) => n.endsWith('.txt')).sort()
  for (const datei of dateien) {
    const rolle = datei.replace(/\.txt$/, '')
    const ziel = path.join(JOBS, `${rolle}.json`)
    if (await gibtEs(ziel)) {
      const vorhanden = JSON.parse(await readFile(ziel, 'utf8'))
      const noetig = felderVon(await readFile(path.join(ROLES, datei), 'utf8'))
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
    const felder = Object.fromEntries(felderVon(await readFile(path.join(ROLES, datei), 'utf8')).map((k) => [k, '']))
    await schreibeJson(ziel, {
      rolle,
      hinweis: `Felder füllen, dann: node .agents/run.mjs --role ${rolle}`,
      felder,
    })
    console.log(`angelegt: ${rolle} (${Object.keys(felder).join(', ')})`)
  }
  return 0
}

function starte(befehl, argumente) {
  const kind = spawn(befehl, argumente.argv, {
    cwd: ROOT,
    detached: true,
    stdio: 'ignore',
    env: { ...process.env, ...(argumente.env ?? {}), AGENT_RUN: argumente.id },
  })
  kind.on('error', (fehler) => {
    appendFileSync(
      path.join(ROOT, 'artifacts', 'agents', 'spawn-fehler.log'),
      `${new Date().toISOString()} ${argumente.id}: ${fehler.message}\n`,
    )
  })
  kind.unref()
  return kind.pid
}

function beende(pid) {
  if (!pid) return
  if (process.platform === 'win32') spawnSync('taskkill', ['/PID', String(pid), '/T', '/F'])
  else {
    try {
      process.kill(pid, 'SIGKILL')
    } catch {
      // Prozess war schon weg.
    }
  }
}

async function warte(dir, sekunden) {
  const ende = Date.now() + sekunden * 1000
  while (Date.now() < ende) {
    if (await gibtEs(path.join(dir, 'exit.json'))) return true
    await new Promise((r) => setTimeout(r, 500))
  }
  return false
}

async function neuesteZeit(verzeichnis) {
  let neueste = 0
  for (const eintrag of await readdir(verzeichnis, { withFileTypes: true })) {
    const voll = path.join(verzeichnis, eintrag.name)
    const info = await stat(voll)
    neueste = Math.max(neueste, info.isDirectory() ? await neuesteZeit(voll) : info.mtimeMs)
  }
  return neueste
}

async function raeumeAuf() {
  const ziel = path.join(BASE, 'agent_result')
  if (!existsSync(ziel)) return
  const grenze = Date.now() - 24 * 60 * 60 * 1000
  for (const eintrag of await readdir(ziel, { withFileTypes: true })) {
    if (!eintrag.isDirectory() || eintrag.name.startsWith('.')) continue
    const voll = path.join(ziel, eintrag.name)
    if ((await neuesteZeit(voll)) < grenze) await rm(voll, { recursive: true, force: true })
  }
}

async function start(opt) {
  if (opt.fehler) return blocke(opt.fehler)
  if (!opt.role) return blocke('--role fehlt (oder --init)')
  if (!['check', 'dry', 'llm'].includes(opt.mode)) return blocke(`Unbekannter Modus: ${opt.mode} (check, dry, llm)`)
  const jobPfad = path.join(JOBS, `${opt.role}.json`)
  if (!(await gibtEs(jobPfad))) return blocke(`Keine Auftragsvorlage: ${jobPfad}; erst node .agents/run.mjs --init`)
  const job = JSON.parse(await readFile(jobPfad, 'utf8'))
  const felder = { ...job.felder, ...opt.set }
  const vorlage = await readFile(path.join(ROLES, `${opt.role}.txt`), 'utf8')
  const noetig = felderVon(vorlage)
  const leer = noetig.filter((k) => !String(felder[k] ?? '').trim())
  if (leer.length) return blocke(`Leere Pflichtfelder: ${leer.join(', ')}`)

  const befehl = String(felder.befehl ?? '')
  if (opt.mode === 'check' && befehl) {
    const grund = pruefeBefehl(befehl)
    if (grund) return blocke(`Befehl verweigert (${grund}): ${befehl}`)
  }

  await raeumeAuf()
  if (opt.mode === 'llm') await rm(path.join(BASE, 'agent_result', opt.role), { recursive: true, force: true })
  const id = `${stamp()}-${opt.role}-${randomUUID().slice(0, 6)}`
  letzterLauf = id
  const dir = path.join(RUNS, id)
  await mkdir(dir, { recursive: true })
  const prompt = vorlage.replace(PLATZHALTER, (_, k) => String(felder[k] ?? ''))
  const relativ = path.posix.join('artifacts', 'agents', 'runs', id)
  await writeFile(path.join(dir, 'prompt.txt'), prompt, 'utf8')
  await schreibeJson(path.join(dir, 'job.json'), { rolle: opt.role, modus: opt.mode, felder })
  await schreibeJson(path.join(dir, 'meta.json'), {
    id,
    rolle: opt.role,
    modus: opt.mode,
    gestartet: new Date().toISOString(),
    felder,
  })
  await schreibeJson(jobPfad, {
    ...job,
    felder: Object.fromEntries(Object.keys(job.felder ?? {}).map((k) => [k, ''])),
  })

  if (opt.mode === 'dry') {
    await schreibeJson(path.join(dir, 'exit.json'), { exit: 0, beendet: new Date().toISOString(), trocken: true })
  } else if (opt.mode === 'llm') {
    const pid = starte(process.execPath, { id, env: opt.env, argv: [path.join(BASE, 'llm.mjs'), id] })
    await schreibeJson(path.join(dir, 'pid.json'), { pid })
  } else if (opt.mode === 'check') {
    if (!befehl) return blocke(`Modus check braucht das Feld befehl`)
    const skript = [
      '#!/usr/bin/env bash',
      'exec >> "$2" 2>&1',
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
      'printf \'{"exit":%d,"beendet":"%s"}\\n\' "$code" "$(date -Iseconds)" > "$1"',
      'exit "$code"',
      '',
    ].join('\n')
    await writeFile(path.join(dir, 'check.sh'), skript, 'utf8')
    const pid = starte('bash', {
      id,
      env: opt.env,
      argv: [
        path.posix.join(relativ, 'check.sh'),
        path.posix.join(relativ, 'exit.json'),
        path.posix.join(relativ, 'run.log'),
      ],
    })
    await schreibeJson(path.join(dir, 'pid.json'), { pid })
  }

  console.log(`RUN=${id}`)
  console.log(`MODUS=${opt.mode}`)
  console.log(`PROMPT=${relativ}/prompt.txt`)
  console.log(`LOG=${relativ}/run.log`)
  console.log(`AUFTRAG_ZURUECKGESETZT=.agents/jobs/${opt.role}.json`)
  if (opt.wait) {
    const fertig = await warte(dir, opt.timeout)
    if (!fertig) {
      const pidDatei = path.join(dir, 'pid.json')
      const pid = existsSync(pidDatei) ? JSON.parse(await readFile(pidDatei, 'utf8')).pid : null
      beende(pid)
      await schreibeJson(path.join(dir, 'exit.json'), { exit: 124, beendet: new Date().toISOString(), timeout: opt.timeout })
    }
    console.log(fertig ? 'STATUS=beendet' : `STATUS=abbruch nach ${opt.timeout}s (Exit 124)`)
  }
  return 0
}

async function selbsttest() {
  const jobPfad = path.join(JOBS, 'preflight.json')
  const vorher = existsSync(jobPfad) ? await readFile(jobPfad, 'utf8') : null
  const jobBasher = path.join(JOBS, 'basher.json')
  const vorherBasher = existsSync(jobBasher) ? await readFile(jobBasher, 'utf8') : null
  const ergebnisse = []
  const pruefe = (name, wert) => ergebnisse.push(`${wert ? 'PASS' : 'FAIL'} ${name}`)
  const auftrag = { befehl: 'echo probe', hinweis: 'Selbsttest' }

  const vorherAnzahl = existsSync(RUNS) ? (await readdir(RUNS)).length : 0
  pruefe('Modus vor dem Schreiben geprueft', (await start({ role: 'preflight', mode: 'quatsch', set: auftrag })) === 2)
  pruefe('kein Laufverzeichnis bei ungueltigem Modus', (existsSync(RUNS) ? (await readdir(RUNS)).length : 0) === vorherAnzahl)
  await start({ role: 'preflight', mode: 'dry', set: auftrag })
  const erster = letzterLauf
  await start({ role: 'preflight', mode: 'check', set: auftrag, wait: true, timeout: 30 })
  const id = letzterLauf
  const dir = path.join(RUNS, id)
  const log = existsSync(path.join(dir, 'run.log')) ? await readFile(path.join(dir, 'run.log'), 'utf8') : ''
  const exit = existsSync(path.join(dir, 'exit.json')) ? JSON.parse(await readFile(path.join(dir, 'exit.json'), 'utf8')) : null
  const job = JSON.parse(await readFile(jobPfad, 'utf8'))

  pruefe('Protokoll enthaelt probe', log.includes('probe'))
  pruefe('Exit 0', exit?.exit === 0)
  pruefe('Auftrag geleert', Object.values(job.felder).every((v) => v === ''))
  pruefe('Vorlage unveraendert', !('zuletzt' in job))
  pruefe('neue ID je Lauf', id !== erster && Boolean(erster))
  pruefe('Guard blockt python -c', (await start({ role: 'preflight', mode: 'check', set: { befehl: 'python -c "print(1)"', hinweis: 'x' } })) === 2)
  pruefe('Guard blockt Umleitung', (await start({ role: 'preflight', mode: 'check', set: { befehl: 'echo x>artifacts/x', hinweis: 'x' } })) === 2)
  pruefe('Guard blockt Secret-Pfad', (await start({ role: 'preflight', mode: 'check', set: { befehl: 'cat .agents/.env', hinweis: 'x' } })) === 2)
  pruefe('Guard blockt py -3 -c', (await start({ role: 'preflight', mode: 'check', set: { befehl: 'py -3 -c "print(1)"', hinweis: 'x' } })) === 2)

  const keysDatei = process.env.AGENT_KEYS_FILE || ''
  const keysListe = process.env.AGENT_KEYS || process.env.NVIDIA_API_KEY || process.env.NVIDIA_NIM_API_KEY || ''
  if (keysDatei || keysListe) {
    await start({
      role: 'basher',
      mode: 'llm',
      set: { befehl: 'echo selbsttest' },
      env: { AGENT_KEYS_FILE: keysDatei, AGENT_KEYS: process.env.AGENT_KEYS || '' },
      wait: true,
      timeout: 240,
    })
    const llmDir = path.join(RUNS, letzterLauf)
    const llmLog = existsSync(path.join(llmDir, 'run.log'))
      ? await readFile(path.join(llmDir, 'run.log'), 'utf8')
      : ''
    const llmExit = existsSync(path.join(llmDir, 'exit.json'))
      ? JSON.parse(await readFile(path.join(llmDir, 'exit.json'), 'utf8'))
      : null
    pruefe('llm: Exit 0 gegen NVIDIA', llmExit?.exit === 0)
    pruefe('llm: Werkzeug wirklich ausgefuehrt', llmLog.includes('TOOL run_command') && llmLog.includes('selbsttest'))
    pruefe('llm: kein Schluessel im Protokoll', !TOKEN_TEST.test(llmLog))
  } else {
    ergebnisse.push('SKIP llm: echter Lauf (keine NVIDIA-Schluessel gesetzt)')
  }

  const ciLauf = (matrix) =>
    spawnSync(process.execPath, [path.join('.agents', 'ci.mjs'), '--matrix', matrix, '--ci'], {
      cwd: ROOT,
      encoding: 'utf8',
    })
  const summaryVon = async (ausgabe) => {
    const treffer = String(ausgabe).match(/SUMMARY=(\S+)/)
    if (!treffer) return null
    return JSON.parse(await readFile(path.join(ROOT, treffer[1]), 'utf8'))
  }
  const gut = ciLauf('ci/selftest.json')
  const gutDaten = await summaryVon(gut.stdout)
  pruefe('CI: Gesamt-Exit 0', gut.status === 0 && gutDaten?.gesamt === 0)
  pruefe(
    'CI: jeder Job mit eigenem Log',
    Boolean(gutDaten) && gutDaten.jobs.length === 3 && gutDaten.jobs.every((j) => j.exit === 0 && j.logBytes > 0),
  )
  const rot = ciLauf('ci/selftest-fail.json')
  const rotDaten = await summaryVon(rot.stdout)
  pruefe('CI: Fehlerjob macht Gesamtlauf rot', rot.status === 1 && rotDaten?.gesamt === 1)
  pruefe(
    'CI: uebrige Jobs bleiben gruen',
    Boolean(rotDaten) && rotDaten.jobs.filter((j) => j.exit === 0).length === 2,
  )

  const verdaechtig = []
  const scanne = async (verzeichnis) => {
    for (const eintrag of await readdir(verzeichnis, { withFileTypes: true })) {
      const voll = path.join(verzeichnis, eintrag.name)
      if (eintrag.isDirectory()) {
        await scanne(voll)
        continue
      }
      if (eintrag.name === '.env') continue
      const text = await readFile(voll, 'utf8').catch(() => '')
      if (TOKEN_TEST.test(text) || /sk-[A-Za-z0-9_-]{20,}/.test(text)) verdaechtig.push(path.relative(ROOT, voll))
    }
  }
  await scanne(BASE)
  pruefe('keine Schluessel unter .agents', verdaechtig.length === 0)

  const belastet = []
  for (const eintrag of await readdir(RUNS, { withFileTypes: true })) {
    if (!eintrag.isDirectory()) continue
    const datei = path.join(RUNS, eintrag.name, 'run.log')
    if (!existsSync(datei)) continue
    if (TOKEN_TEST.test(await readFile(datei, 'utf8'))) belastet.push(eintrag.name)
  }
  pruefe('kein Schluessel in Laufprotokollen', belastet.length === 0)

  if (vorher !== null) await writeFile(jobPfad, vorher, 'utf8')
  if (vorherBasher !== null) await writeFile(jobBasher, vorherBasher, 'utf8')
  const fehler = ergebnisse.filter((z) => z.startsWith('FAIL')).length
  const bestanden = ergebnisse.filter((z) => z.startsWith('PASS')).length
  const offen = ergebnisse.filter((z) => z.startsWith('SKIP')).length
  console.log(ergebnisse.join('\n'))
  console.log(`SELFTEST ${fehler ? 'FAIL' : 'PASS'} (${bestanden} PASS, ${offen} SKIP, ${fehler} FAIL)`)
  return fehler ? 1 : 0
}

const opt = args(process.argv.slice(2))
if (opt.selfTest) process.exitCode = await selbsttest()
else process.exitCode = opt.init ? await init() : await start(opt)
