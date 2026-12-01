// Füllt eine Rollenvorlage, startet einen Lauf und schreibt das Protokoll nach artifacts/agents.
import { spawn, spawnSync } from 'node:child_process'
import { randomUUID } from 'node:crypto'
import { appendFileSync, existsSync } from 'node:fs'
import { mkdir, readdir, readFile, rm, stat, writeFile, access } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { pruefeBefehl } from './guard.mjs'
import { ladeEnv } from './env.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
ladeEnv()
const BASE = path.join(ROOT, '.agents')
const ROLES = path.join(BASE, 'roles')
const JOBS = path.join(BASE, 'jobs')
const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')
const PLATZHALTER = /\{\{([a-zA-Z0-9_]+)\}\}/g
process.stdout.on('error', (fehler) => {
  if (fehler.code === 'EPIPE') process.exit(0)
})

function blocke(text) {
  console.log(`BLOCK: ${text}`)
  return 2
}

function args(argv) {
  const opt = { set: {}, env: {}, mode: 'llm', role: null, payload: null, init: false, wait: false, timeout: 600 }
  for (let i = 0; i < argv.length; i += 1) {
    const a = argv[i]
    if (a === '--init') opt.init = true
    else if (a === '--role') opt.role = argv[++i]
    else if (a === '--mode') opt.mode = argv[++i]
    else if (a === '--payload') opt.payload = argv[++i]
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
      hinweis: `Felder füllen, dann: node .agents/ci/run.mjs --role ${rolle}`,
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
  let eintraege = []
  try {
    eintraege = await readdir(verzeichnis, { withFileTypes: true })
  } catch {
    return neueste
  }
  for (const eintrag of eintraege) {
    const voll = path.join(verzeichnis, eintrag.name)
    try {
      const info = await stat(voll)
      neueste = Math.max(neueste, info.isDirectory() ? await neuesteZeit(voll) : info.mtimeMs)
    } catch {
      // Eintrag ist waehrend des Scans verschwunden.
    }
  }
  return neueste
}

async function raeumeAuf() {
  const ziel = path.join(BASE, 'agent_result')
  if (!existsSync(ziel)) return
  const grenze = Date.now() - 24 * 60 * 60 * 1000
  let eintraege = []
  try {
    eintraege = await readdir(ziel, { withFileTypes: true })
  } catch {
    return
  }
  for (const eintrag of eintraege) {
    if (!eintrag.isDirectory() || eintrag.name.startsWith('.') || /^\d+$/.test(eintrag.name)) continue
    const voll = path.join(ziel, eintrag.name)
    if ((await neuesteZeit(voll)) < grenze) await rm(voll, { recursive: true, force: true })
  }
}

async function start(opt) {
  if (opt.fehler) return blocke(opt.fehler)
  if (opt.payload) {
    let nutzlast
    try {
      nutzlast = JSON.parse(await readFile(path.resolve(ROOT, opt.payload), 'utf8'))
    } catch (fehler) {
      return blocke(`Payload nicht lesbar: ${opt.payload} (${fehler.message})`)
    }
    opt.role = nutzlast.rolle ?? opt.role
    opt.mode = nutzlast.modus ?? opt.mode
    opt.set = { ...(nutzlast.felder ?? {}), ...opt.set }
  }
  if (!opt.role) return blocke('--role fehlt (oder --init)')
  if (!['check', 'dry', 'llm'].includes(opt.mode)) return blocke(`Unbekannter Modus: ${opt.mode} (check, dry, llm)`)
  const jobPfad = path.join(JOBS, `${opt.role}.json`)
  if (!(await gibtEs(jobPfad))) return blocke(`Keine Auftragsvorlage: ${jobPfad}; erst node .agents/ci/run.mjs --init`)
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
  const id = `${stamp()}-${opt.role}-${randomUUID().slice(0, 6)}`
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
    const env = { AGENT_RESULT_DIR: path.join('.agents', 'agent_result', id), ...(opt.env ?? {}) }
    const pid = starte(process.execPath, { id, env, argv: [path.join(BASE, 'ci', 'llm.mjs'), id] })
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
      `node .agents/ci/publish-check.mjs ${JSON.stringify(opt.role)} ${JSON.stringify(id)} || true`,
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

const opt = args(process.argv.slice(2))
process.exitCode = opt.init ? await init() : await start(opt)
