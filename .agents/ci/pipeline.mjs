// Minimale lokale Pipeline: Queue, zwei Worker, Handoffs, Run-Zaehler in AGENTS.md.
import { spawn, spawnSync } from 'node:child_process'
import { existsSync } from 'node:fs'
import { cp, mkdir, readFile, readdir, stat, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { ladeEnv } from './env.mjs'

ladeEnv()
const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
const BASE = path.join(ROOT, '.agents')
const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')
const ERGEBNISSE = path.join(BASE, 'agent_result')
const AGENTS = path.join(ROOT, 'AGENTS.md')
const MAX_WORKER = 2

const argv = process.argv.slice(2)
const wert = (name, vorgabe) => (argv.includes(name) ? argv[argv.indexOf(name) + 1] : vorgabe)
const flagge = (name) => argv.includes(name)
const planPfad = wert('--plan', '')
const fortsetzen = flagge('--resume')
const nurStatus = flagge('--status')
const gesamtGrenze = Number(wert('--timeout', '900')) * 1000
const jobGrenze = Number(wert('--job-timeout', '600')) * 1000

const schlaf = (ms) => new Promise((f) => setTimeout(f, ms))
const gibtEs = (p) => existsSync(p)

async function beende(runId) {
  if (!runId) return
  const datei = path.join(RUNS, runId, 'pid.json')
  if (!gibtEs(datei)) return
  try {
    const pid = JSON.parse(await readFile(datei, 'utf8')).pid
    if (pid) spawnSync('taskkill', ['/PID', String(pid), '/T', '/F'], { stdio: 'ignore' })
  } catch {
    // Prozess war schon beendet.
  }
}

async function lastRun() {
  const text = await readFile(AGENTS, 'utf8')
  const treffer = text.match(/^Last run:\s*(\d+)\s*$/m)
  return treffer ? Number(treffer[1]) : 0
}

async function setLastRun(nummer) {
  const text = await readFile(AGENTS, 'utf8')
  const neu = text.replace(/^Last run:\s*\d+\s*$/m, `Last run: ${nummer}`)
  if (neu === text) throw new Error('Last run Zeile fehlt in AGENTS.md')
  await writeFile(AGENTS, neu, 'utf8')
}

async function speichere(run) {
  if (run.abgeschlossen) return
  const text = JSON.stringify(
    run.manifest,
    (schluessel, wert) =>
      schluessel === 'env' && wert && typeof wert === 'object'
        ? Object.fromEntries(Object.keys(wert).map((k) => [k, '***']))
        : wert,
    2,
  )
  await writeFile(path.join(run.pfad, 'manifest.json'), `${text}\n`, 'utf8')
}

async function neuesterOffener() {
  if (!gibtEs(ERGEBNISSE)) return null
  const nummern = (await readdir(ERGEBNISSE)).filter((n) => /^\d+$/.test(n)).map(Number).sort((a, b) => b - a)
  for (const nummer of nummern) {
    const pfad = path.join(ERGEBNISSE, String(nummer))
    const datei = path.join(pfad, 'manifest.json')
    if (!gibtEs(datei)) continue
    const manifest = JSON.parse(await readFile(datei, 'utf8'))
    if (manifest.status !== 'beendet') return { nummer, pfad, manifest }
  }
  return null
}

async function neuenRun(plan) {
  const nummer = (await lastRun()) + 1
  const pfad = path.join(ERGEBNISSE, String(nummer))
  await mkdir(pfad, { recursive: true })
  const manifest = {
    run: nummer,
    name: plan.name ?? `lauf-${nummer}`,
    status: 'laeuft',
    gestartet: new Date().toISOString(),
    beendet: null,
    jobs: (plan.jobs ?? []).map((job, i) => ({
      nr: String(i + 1).padStart(3, '0'),
      rolle: job.rolle,
      modus: job.modus ?? 'llm',
      felder: job.felder ?? {},
      env: job.env ?? {},
      status: 'offen',
      herkunft: null,
      runId: null,
      exit: null,
      handoffs: [],
    })),
  }
  const run = { nummer, pfad, manifest }
  await speichere(run)
  return run
}

function handoffsAus(text) {
  const liste = []
  for (const zeile of String(text).split(/\r?\n/)) {
    const treffer = zeile.match(/^HANDOFF\s+(\{.*\})\s*$/)
    if (!treffer) continue
    try {
      const h = JSON.parse(treffer[1])
      if (h.rolle) liste.push({ rolle: h.rolle, modus: h.modus ?? 'llm', felder: h.felder ?? {}, env: h.env ?? {} })
    } catch {
      // Ungueltige Handoff-Zeile wird ignoriert; das Protokoll bleibt lesbar.
    }
  }
  return liste
}

function starte(job) {
  const argumente = [path.join('.agents', 'ci', 'run.mjs'), '--role', job.rolle, '--mode', job.modus]
  for (const [schluessel, wertigkeit] of Object.entries(job.felder ?? {})) argumente.push('--set', `${schluessel}=${wertigkeit}`)
  for (const [schluessel, wertigkeit] of Object.entries(job.env ?? {})) argumente.push('--env', `${schluessel}=${wertigkeit}`)
  return new Promise((fertig) => {
    const kind = spawn(process.execPath, argumente, { cwd: ROOT, windowsHide: true })
    let aus = ''
    kind.stdout.on('data', (d) => (aus += d))
    kind.stderr.on('data', (d) => (aus += d))
    kind.on('error', (fehler) => fertig({ runId: null, aus: `${aus}\nSTART-FEHLER ${fehler.message}` }))
    kind.on('close', () => {
      const zeile = aus.split(/\r?\n/).find((z) => z.startsWith('RUN=')) ?? ''
      fertig({ runId: zeile.slice(4).trim() || null, aus })
    })
  })
}

async function kopiere(wennDa, nach) {
  if (!gibtEs(wennDa)) return false
  await cp(wennDa, nach, { force: true })
  return true
}

async function arbeite(run, job) {
  job.status = 'laufend'
  await speichere(run)
  const startZeit = Date.now()
  const ziel = path.join(run.pfad, 'jobs', job.nr)
  job.env = { ...(job.env ?? {}), AGENT_RESULT_DIR: path.relative(ROOT, ziel) }
  const { runId, aus } = await starte(job)
  job.runId = runId
  await mkdir(ziel, { recursive: true })
  if (run.abgebrochen) {
    job.status = 'fehler'
    job.exit = 124
    await speichere(run)
    return
  }
  if (!runId) {
    job.status = 'fehler'
    job.exit = 2
    await writeFile(path.join(ziel, 'result.md'), `START FEHLGESCHLAGEN\n\n${aus}\n`, 'utf8')
    await speichere(run)
    return
  }
  const laufDir = path.join(RUNS, runId)
  const ende = Date.now() + jobGrenze
  while (!gibtEs(path.join(laufDir, 'exit.json')) && Date.now() < ende) await schlaf(500)
  let exit = 124
  if (gibtEs(path.join(laufDir, 'exit.json'))) {
    try {
      exit = JSON.parse(await readFile(path.join(laufDir, 'exit.json'), 'utf8')).exit ?? 99
    } catch {
      exit = 99
    }
  }
  const quelle = path.join(ziel, 'ergebnis.md')
  const frist = Date.now() + 15000
  let frisch = false
  while (Date.now() < frist) {
    if (gibtEs(quelle)) {
      const { mtimeMs } = await stat(quelle)
      if (mtimeMs >= startZeit - 2000) {
        frisch = true
        break
      }
    }
    await schlaf(250)
  }
  const text = exit === 0 && frisch ? await readFile(quelle, 'utf8') : ''
  await writeFile(path.join(ziel, 'result.md'), text || `EXIT=${exit}\n(kein Ergebnis)\n`, 'utf8')
  if (exit === 124) {
    const pidDatei = path.join(laufDir, 'pid.json')
    if (gibtEs(pidDatei)) {
      try {
        const pid = JSON.parse(await readFile(pidDatei, 'utf8')).pid
        if (pid) spawnSync('taskkill', ['/PID', String(pid), '/T', '/F'], { stdio: 'ignore' })
      } catch {
        // Prozess war schon beendet.
      }
    }
  }
  await kopiere(path.join(laufDir, 'job.json'), path.join(ziel, 'job.json'))
  await kopiere(path.join(laufDir, 'run.log'), path.join(ziel, 'run.log'))
  job.exit = exit
  job.status = exit === 0 ? 'ok' : 'fehler'
  if (run.abgebrochen) {
    await speichere(run)
    return
  }
  const handoffs = job.modus === 'check' ? handoffsAus(text) : []
  for (const h of handoffs) {
    run.manifest.jobs.push({
      nr: String(run.manifest.jobs.length + 1).padStart(3, '0'),
      rolle: h.rolle,
      modus: h.modus,
      felder: h.felder,
      env: h.env,
      status: 'offen',
      herkunft: job.nr,
      runId: null,
      exit: null,
      handoffs: [],
    })
    job.handoffs.push(h.rolle)
  }
  await speichere(run)
}

async function fuehreAus(run) {
  const ende = Date.now() + gesamtGrenze
  const aktiv = new Set()
  while (Date.now() < ende) {
    for (const job of run.manifest.jobs.filter((j) => j.status === 'offen')) {
      if (aktiv.size >= MAX_WORKER) break
      const lauf = arbeite(run, job).finally(() => aktiv.delete(lauf))
      aktiv.add(lauf)
    }
    if (!aktiv.size && !run.manifest.jobs.some((j) => j.status === 'offen' || j.status === 'laufend')) break
    await schlaf(500)
  }
  run.abgebrochen = true
  for (const job of run.manifest.jobs) {
    if (job.status === 'laufend') {
      await beende(job.runId)
      job.status = 'fehler'
      job.exit = 124
    }
  }
  await Promise.race([Promise.allSettled([...aktiv]), schlaf(5000)])
  run.manifest.status = 'beendet'
  run.manifest.beendet = new Date().toISOString()
  await speichere(run)
  run.abgeschlossen = true
  await setLastRun(Math.max(await lastRun(), run.nummer))
  const fehler = run.manifest.jobs.filter((j) => j.status !== 'ok').length
  console.log(`RUN=${run.nummer}`)
  console.log(`MANIFEST=${path.relative(ROOT, path.join(run.pfad, 'manifest.json'))}`)
  console.log(`JOBS=${run.manifest.jobs.length} FEHLER=${fehler}`)
  console.log(`LAST_RUN=${await lastRun()}`)
  return fehler === 0 ? 0 : 1
}

async function status() {
  const offen = await neuesterOffener()
  if (!offen) {
    console.log(`KEIN_OFFENER_LAUF LAST_RUN=${await lastRun()}`)
    return 0
  }
  const zaehler = (s) => offen.manifest.jobs.filter((j) => j.status === s).length
  console.log(`RUN=${offen.nummer} STATUS=${offen.manifest.status}`)
  console.log(`OFFEN=${zaehler('offen')} LAEUFT=${zaehler('laufend')} OK=${zaehler('ok')} FEHLER=${zaehler('fehler')}`)
  return 0
}

let run
if (nurStatus) {
  process.exitCode = await status()
} else if (fortsetzen) {
  run = await neuesterOffener()
  if (!run) {
    console.log(`KEIN_OFFENER_LAUF LAST_RUN=${await lastRun()}`)
    process.exitCode = 0
  } else {
    for (const job of run.manifest.jobs) {
      if (job.status !== 'laufend') continue
      await beende(job.runId)
      job.status = 'offen'
    }
    run.manifest.status = 'laeuft'
    await speichere(run)
    process.exitCode = await fuehreAus(run)
  }
} else if (planPfad) {
  const plan = JSON.parse(await readFile(path.resolve(ROOT, planPfad), 'utf8'))
  if (!Array.isArray(plan.jobs) || !plan.jobs.length) {
    console.log('BLOCK: Plan ohne jobs')
    process.exitCode = 2
  } else if (await neuesterOffener()) {
    console.log('BLOCK: offener Lauf vorhanden; erst --resume oder abschliessen')
    process.exitCode = 2
  } else {
    run = await neuenRun(plan)
    process.exitCode = await fuehreAus(run)
  }
} else {
  console.log('BLOCK: --plan <datei>, --resume oder --status noetig')
  process.exitCode = 2
}
