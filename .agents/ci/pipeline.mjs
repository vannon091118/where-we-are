// Asynchrone Agenten-Runtime: Inbox, Daemon-Lock, zwei Worker, Key-Leases,
// validierte Handoffs, unveraenderliche Job-Ergebnisse und genau ein Commit.
import { spawn, spawnSync } from 'node:child_process'
import { closeSync, existsSync, openSync } from 'node:fs'
import { cp, mkdir, readFile, readdir, rename, rm, stat, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { randomUUID } from 'node:crypto'
import { ladeEnv, schluessel } from './env.mjs'

ladeEnv()
const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
const BASE = path.join(ROOT, '.agents')
const RES = path.join(BASE, 'agent_result')
const ARCHIV = path.join(RES, 'jobs')
const ARCHIV_MAX = Number(process.env.AGENT_RESULT_KEEP || '5')
const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')
const INBOX = path.join(BASE, 'inbox')
const KEYS = path.join(BASE, 'keys')
const LOCK = path.join(BASE, 'runtime.lock')
const AGENTS = path.join(ROOT, 'AGENTS.md')
const LOG = path.join(ROOT, 'artifacts', 'agents', 'runtime.log')

const MAX_WORKER = 2
const MAX_TIEFE = 12
const MAX_JOBS = 100
const TOKEN = randomUUID()
let HAT_LOCK = false
const ROLLEN = new Set([
  'harvest',
  'reason',
  'crosscheck',
  'synthesize',
  'harden',
  'compress',
  'publish',
  'kontext',
  'thinker',
  'code-searcher',
  'code-researcher',
  'file-picker',
  'editor',
  'basher',
  'gate',
  'preflight',
])
const HANDOFF_ZIELE = new Set([
  'harvest',
  'reason',
  'crosscheck',
  'synthesize',
  'harden',
  'compress',
  'publish',
  'thinker',
  'code-searcher',
  'code-researcher',
  'file-picker',
  'editor',
  'kontext',
  'basher',
  'gate',
])

const argv = process.argv.slice(2)
const wert = (name, vorgabe) => (argv.includes(name) ? argv[argv.indexOf(name) + 1] : vorgabe)
const flagge = (name) => argv.includes(name)
const planPfad = wert('--plan', '')
const submitPfad = wert('--submit', '')
const fortsetzen = flagge('--resume')
const nurStatus = flagge('--status')
const daemonModus = flagge('--daemon')
const warten = flagge('--wait')
const jobGrenze = Number(wert('--job-timeout', '600')) * 1000

const schlaf = (ms) => new Promise((f) => setTimeout(f, ms))
const stamp = () => new Date().toISOString().replace(/[:.]/g, '-').slice(0, 19)
const zufall = () => Math.random().toString(36).slice(2, 8)
const gibtEs = (p) => existsSync(p)

async function lastRun() {
  const text = await readFile(AGENTS, 'utf8')
  const treffer = text.match(/^Last run:\s*(\d+)\s*$/m)
  return treffer ? Number(treffer[1]) : 0
}

async function setLastRun(nummer) {
  const text = await readFile(AGENTS, 'utf8')
  const neu = text.replace(/^Last run:\s*\d+\s*$/m, `Last run: ${nummer}`)
  if (neu === text) throw new Error('Last run Zeile fehlt in AGENTS.md')
  const tmp = `${AGENTS}.tmp-${process.pid}`
  await writeFile(tmp, neu, 'utf8')
  await rename(tmp, AGENTS)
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
  if (HAT_LOCK && !(await lockGehoertMir())) throw new Error('Lock verloren: fremder Daemon besitzt die Runtime')
  const ziel = path.join(run.pfad, 'manifest.json')
  const tmp = `${ziel}.tmp-${process.pid}`
  await writeFile(tmp, `${text}\n`, 'utf8')
  await rename(tmp, ziel)
}

async function lockGehoertMir() {
  try {
    const daten = JSON.parse(await readFile(path.join(LOCK, 'pid.json'), 'utf8'))
    return daten.token === TOKEN
  } catch {
    return false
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

async function sperre() {
  for (let versuch = 0; versuch < 3; versuch += 1) {
    try {
      const tmp = `${LOCK}.tmp-${process.pid}`
      await rm(tmp, { recursive: true, force: true })
      await mkdir(tmp)
      await writeFile(path.join(tmp, 'pid.json'), `${JSON.stringify({ pid: process.pid, token: TOKEN, seit: new Date().toISOString() })}\n`, 'utf8')
      await rename(tmp, LOCK)
      HAT_LOCK = true
      return true
    } catch {
      try {
        const alt = JSON.parse(await readFile(path.join(LOCK, 'pid.json'), 'utf8')).pid
        if (pidLebt(alt)) return false
      } catch {
        // Lock ohne lesbare PID ist stale.
      }
      await rm(LOCK, { recursive: true, force: true })
    }
  }
  return false
}

async function freigeben() {
  try {
    const alt = JSON.parse(await readFile(path.join(LOCK, 'pid.json'), 'utf8'))
    if (alt.token === TOKEN) await rm(LOCK, { recursive: true, force: true })
  } catch {
    // Lock fehlt bereits.
  }
}

async function archiviere(run) {
  if (!gibtEs(run.pfad)) return false
  await mkdir(ARCHIV, { recursive: true })
  const ziel = path.join(ARCHIV, String(run.nummer))
  if (gibtEs(ziel)) return false
  await rename(run.pfad, ziel)
  run.pfad = ziel
  const nummern = (await readdir(ARCHIV)).filter((n) => /^\d+$/.test(n)).sort((a, b) => Number(a) - Number(b))
  for (const alt of nummern.slice(0, Math.max(0, nummern.length - ARCHIV_MAX))) {
    await rm(path.join(ARCHIV, alt), { recursive: true, force: true })
  }
  return true
}

async function archiviereAbgeschlossene() {
  if (!gibtEs(RES)) return
  for (const name of await readdir(RES)) {
    if (!/^\d+$/.test(name)) continue
    const pfad = path.join(RES, name)
    const datei = path.join(pfad, 'manifest.json')
    if (!gibtEs(datei)) continue
    try {
      const manifest = JSON.parse(await readFile(datei, 'utf8'))
      if (manifest.status !== 'running' && manifest.commit === 'done') {
        await archiviere({ nummer: Number(name), pfad })
      }
    } catch {
      // Unlesbares Manifest bleibt liegen und wird nicht geloescht.
    }
  }
}

async function neuesterOffener() {
  if (!gibtEs(RES)) return null
  const nummern = (await readdir(RES)).filter((n) => /^\d+$/.test(n)).map(Number).sort((a, b) => a - b)
  for (const nummer of nummern) {
    const pfad = path.join(RES, String(nummer))
    const datei = path.join(pfad, 'manifest.json')
    if (!gibtEs(datei)) continue
    const manifest = JSON.parse(await readFile(datei, 'utf8'))
    const offen = manifest.status === 'running' || manifest.commit === 'pending'
    if (offen) return { nummer, pfad, manifest }
  }
  return null
}

function neueJobs(jobs, tiefe, herkunft) {
  return jobs.map((job, i) => ({
    nr: String(i + 1).padStart(3, '0'),
    rolle: job.rolle,
    modus: job.modus ?? 'llm',
    felder: job.felder ?? {},
    env: job.env ?? {},
    status: 'offen',
    herkunft: herkunft ?? null,
    dependsOn: job.dependsOn ?? [],
    tiefe,
    runId: null,
    key: null,
    exit: null,
    handoffs: [],
  }))
}

function planFehler(plan) {
  const nummern = new Set((plan.jobs ?? []).map((_, i) => String(i + 1).padStart(3, '0')))
  for (const [i, job] of (plan.jobs ?? []).entries()) {
    if (!ROLLEN.has(job.rolle)) return `unbekannte Rolle ${job.rolle}`
    for (const dep of job.dependsOn ?? []) {
      if (!nummern.has(dep)) return `Abhaengigkeit ${dep} existiert nicht`
      if (dep >= String(i + 1).padStart(3, '0')) return `Abhaengigkeit ${dep} ist nicht vor dem Job`
    }
  }
  return ''
}

async function neuenRun(plan, requestId) {
  const fehler = planFehler(plan)
  if (fehler) throw new Error(fehler)
  await mkdir(RES, { recursive: true })
  let nummer = (await lastRun()) + 1
  let pfad = path.join(RES, String(nummer))
  for (;;) {
    try {
      await mkdir(pfad, { recursive: false })
      break
    } catch (fehler) {
      if (fehler.code !== 'EEXIST') throw fehler
      nummer += 1
      pfad = path.join(RES, String(nummer))
    }
  }
  const manifest = {
    run: nummer,
    request: requestId,
    name: plan.name ?? `lauf-${nummer}`,
    status: 'running',
    gestartet: new Date().toISOString(),
    beendet: null,
    commit: 'none',
    jobs: neueJobs(plan.jobs, 0, null),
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
      // Ungueltige Zeile wird ignoriert; das Protokoll bleibt lesbar.
    }
  }
  return liste
}

const HANDOFF_FAEHIG = new Set([
  'harvest',
  'reason',
  'crosscheck',
  'synthesize',
  'harden',
  'compress',
  'kontext',
  'thinker',
  'code-searcher',
  'code-researcher',
  'file-picker',
  'editor',
  'basher',
  'gate',
])

function handoffPruefung(run, job, h) {
  if (!HANDOFF_FAEHIG.has(job.rolle)) return `Rolle ${job.rolle} darf keine Handoffs senden`
  if (!ROLLEN.has(h.rolle)) return `unbekannte Rolle ${h.rolle}`
  if (!HANDOFF_ZIELE.has(h.rolle)) return `Rolle ${h.rolle} ist kein Handoff-Ziel`
  if (h.modus !== 'check' && h.modus !== 'llm') return `ungueltiger Modus ${h.modus}`
  if (job.tiefe + 1 > MAX_TIEFE) return `Handoff-Tiefe ${job.tiefe + 1} > ${MAX_TIEFE}`
  if (run.manifest.jobs.length >= MAX_JOBS) return `Job-Obergrenze ${MAX_JOBS} erreicht`
  const schluesselWert = `${h.rolle}|${h.modus}|${JSON.stringify(h.felder)}`
  if (run.manifest.jobs.some((j) => j.schluessel === schluesselWert)) return 'Duplikat'
  h.schluessel = schluesselWert
  return ''
}

async function raeumeLeases() {
  await mkdir(KEYS, { recursive: true })
  for (const name of await readdir(KEYS).catch(() => [])) {
    if (!name.startsWith('key-') || !name.endsWith('.lock')) continue
    const datei = path.join(KEYS, name)
    try {
      const { pid, seit } = JSON.parse(await readFile(datei, 'utf8'))
      const alt = Date.now() - new Date(seit).getTime()
      if (!pidLebt(pid) || alt > 30 * 60 * 1000) await rm(datei, { force: true })
    } catch {
      await rm(datei, { force: true })
    }
  }
}

async function freierKey() {
  await mkdir(KEYS, { recursive: true })
  const liste = await schluessel().catch(() => [])
  const anzahl = Math.max(1, liste.length)
  for (let i = 0; i < Math.min(anzahl, MAX_WORKER); i += 1) {
    const datei = path.join(KEYS, `key-${i}.lock`)
    try {
      const fd = openSync(datei, 'wx')
      closeSync(fd)
      await writeFile(datei, `${JSON.stringify({ pid: process.pid, seit: new Date().toISOString() })}\n`, 'utf8')
      return { index: i, datei }
    } catch {
      // Lease belegt.
    }
  }
  return null
}

async function keyFrei(lease) {
  if (lease) await rm(lease.datei, { force: true })
}

async function starte(run, job, env) {
  const aufgeloest = {}
  for (const [k, roh] of Object.entries(job.felder ?? {})) {
    let v = String(roh)
    for (const treffer of [...v.matchAll(/\{\{job:(\d{3})\}\}/g)]) {
      const datei = path.join(run.pfad, 'jobs', treffer[1], 'result.md')
      const inhalt = gibtEs(datei) ? await readFile(datei, 'utf8') : ''
      v = v.replaceAll(treffer[0], inhalt)
    }
    aufgeloest[k] = v
  }
  const payload = path.join(run.pfad, 'jobs', job.nr, 'input.json')
  await writeFile(payload, `${JSON.stringify({ rolle: job.rolle, modus: job.modus, felder: aufgeloest }, null, 2)}\n`, 'utf8')
  const argumente = [path.join('.agents', 'ci', 'run.mjs'), '--role', job.rolle, '--mode', job.modus, '--payload', path.relative(ROOT, payload)]
  for (const [k, v] of Object.entries(env)) argumente.push('--env', `${k}=${v}`)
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

async function kopiere(wennDa, nach) {
  if (!gibtEs(wennDa)) return false
  await cp(wennDa, nach, { force: true })
  return true
}

async function arbeite(run, job) {
  if (run.abgeschlossen) return
  if (!(await lockGehoertMir())) return
  job.status = 'laufend'
  const ziel = path.join(run.pfad, 'jobs', job.nr)
  await mkdir(ziel, { recursive: true })
  const lease = await freierKey()
  if (!lease) {
    job.status = 'offen'
    await schlaf(500)
    return
  }
  job.key = lease.index
  job.gestartet = new Date().toISOString()
  const startZeit = Date.now()
  try {
    const env = {
      ...(job.env ?? {}),
      AGENT_RESULT_DIR: path.relative(ROOT, ziel),
      AGENT_KEY_INDEX: String(lease.index),
      AGENT_KEYS_DIR: path.relative(ROOT, KEYS),
    }
    await speichere(run)
    const { runId, aus } = await starte(run, job, env)
    job.runId = runId
    if (!runId) {
      job.status = 'fehler'
      job.exit = 2
      await writeFile(path.join(ziel, 'result.md'), `START FEHLGESCHLAGEN\n\n${aus}\n`, 'utf8')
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
    if (exit === 124 && !gibtEs(path.join(laufDir, 'exit.json'))) await beende(runId)
    const quelle = path.join(ziel, 'ergebnis.md')
    let frisch = false
    const frist = Date.now() + 15000
    while (Date.now() < frist) {
      if (gibtEs(quelle)) {
        const { mtimeMs } = await stat(quelle)
        if (mtimeMs >= startZeit - 2000) {
          frisch = true
          break
        }
      }
      await schlaf(200)
    }
    if (job.status === 'fehler' || !(await lockGehoertMir())) return
    const text = exit === 0 && frisch ? await readFile(quelle, 'utf8') : ''
    const ohneErgebnis = exit === 0 && !frisch
    await writeFile(path.join(ziel, 'result.md'), text || `EXIT=${exit}\n(kein Ergebnis)\n`, 'utf8')
    await kopiere(path.join(laufDir, 'job.json'), path.join(ziel, 'job.json'))
    await kopiere(path.join(laufDir, 'run.log'), path.join(ziel, 'run.log'))
    await writeFile(path.join(ziel, 'exit.json'), `${JSON.stringify({ exit, runId }, null, 2)}\n`, 'utf8')
    job.exit = exit
    job.status = exit === 0 && !ohneErgebnis ? 'ok' : 'fehler'
    if (run.abgeschlossen) return
    if (HANDOFF_FAEHIG.has(job.rolle)) {
      for (const h of handoffsAus(text)) {
        const grund = handoffPruefung(run, job, h)
        if (grund) continue
        run.manifest.jobs.push({
          nr: String(run.manifest.jobs.length + 1).padStart(3, '0'),
          rolle: h.rolle,
          modus: h.modus,
          felder: h.felder,
          env: {},
          status: 'offen',
          herkunft: job.nr,
          tiefe: job.tiefe + 1,
          runId: null,
          key: null,
          exit: null,
          handoffs: [],
          schluessel: h.schluessel,
        })
        job.handoffs.push(h.rolle)
      }
    }
  } catch (fehler) {
    job.status = 'fehler'
    job.exit = 99
    await writeFile(path.join(ziel, 'result.md'), `RUNTIME-FEHLER ${fehler.message}\n`, 'utf8').catch(() => {})
  } finally {
    job.beendet = new Date().toISOString()
    await keyFrei(lease)
    await speichere(run)
  }
}

async function prozess(run) {
  const aktiv = new Set()
  const grenze = Date.now() + Number(process.env.AGENT_RUN_TIMEOUT || '3600') * 1000
  while (true) {
    if (!(await lockGehoertMir())) return
    for (const job of run.manifest.jobs.filter((j) => j.status === 'offen')) {
      if (aktiv.size >= MAX_WORKER) break
      const abhaengig = (job.dependsOn ?? []).map((nr) => run.manifest.jobs.find((j) => j.nr === nr))
      const unaufloesbar = (job.dependsOn ?? []).some((nr) => !run.manifest.jobs.find((j) => j.nr === nr))
      if (unaufloesbar || abhaengig.some((j) => j?.status === 'fehler')) {
        job.status = 'fehler'
        job.exit = unaufloesbar ? 97 : 98
        await speichere(run)
        continue
      }
      if (abhaengig.some((j) => j?.status !== 'ok')) continue
      const lauf = arbeite(run, job).finally(() => aktiv.delete(lauf))
      aktiv.add(lauf)
      await schlaf(50)
    }
    if (Date.now() > grenze) {
      for (const job of run.manifest.jobs) {
        if (job.status === 'offen' || job.status === 'laufend') {
          await beende(job.runId)
          if (job.key !== null && job.key !== undefined) {
            await rm(path.join(KEYS, `key-${job.key}.lock`), { force: true })
          }
          job.status = 'fehler'
          job.exit = 124
        }
      }
      await raeumeLeases()
      await speichere(run)
      break
    }
    if (!aktiv.size && !run.manifest.jobs.some((j) => j.status === 'offen' || j.status === 'laufend')) break
    if (!aktiv.size && !run.manifest.jobs.some((j) => j.status === 'laufend')) {
      const blockiert = run.manifest.jobs.filter((j) => j.status === 'offen')
      if (blockiert.length) {
        for (const job of blockiert) {
          job.status = 'fehler'
          job.exit = 97
        }
        await speichere(run)
        break
      }
    }
    await schlaf(500)
  }
  await Promise.race([Promise.allSettled([...aktiv]), schlaf(5000)])
}

async function finalisiere(run) {
  const terminal = run.manifest.jobs.every((j) => j.status === 'ok' || j.status === 'fehler')
  if (!terminal) return false
  const fehler = run.manifest.jobs.some((j) => j.status !== 'ok')
  run.manifest.status = fehler ? 'completed_with_errors' : 'success'
  run.manifest.beendet = new Date().toISOString()
  if (run.manifest.commit !== 'done') {
    run.manifest.commit = 'pending'
    await speichere(run)
    const alt = await lastRun()
    if (alt < run.nummer) await setLastRun(run.nummer)
    run.manifest.commit = 'done'
    await speichere(run)
  }
  run.abgeschlossen = true
  return true
}

async function naechsteAnfrage() {
  await mkdir(INBOX, { recursive: true })
  const dateien = (await readdir(INBOX)).filter((n) => n.endsWith('.json')).sort()
  if (!dateien.length) return null
  const datei = path.join(INBOX, dateien[0])
  const anfrage = JSON.parse(await readFile(datei, 'utf8'))
  return { datei, anfrage }
}

async function anfrageStarten(run, datei) {
  const roh = JSON.parse(await readFile(datei, 'utf8'))
  const sauber = {
    ...roh,
    jobs: (roh.jobs ?? []).map((j) => ({ ...j, env: Object.fromEntries(Object.keys(j.env ?? {}).map((k) => [k, '***'])) })),
  }
  await writeFile(path.join(run.pfad, 'request.json'), `${JSON.stringify(sauber, null, 2)}\n`, 'utf8')
  await rm(datei, { force: true })
}

async function daemon() {
  if (!(await sperre())) {
    console.log('RUNTIME_LAEUFT')
    return 0
  }
  try {
    await mkdir(path.dirname(LOG), { recursive: true })
    await raeumeLeases()
    await archiviereAbgeschlossene()
    let offen = await neuesterOffener()
    if (offen?.manifest.commit === 'pending') {
      const alt = await lastRun()
      if (alt < offen.nummer) await setLastRun(offen.nummer)
      offen.manifest.commit = 'done'
      offen.abgeschlossen = false
      await speichere(offen)
      offen = null
    }
    if (offen) {
      for (const job of offen.manifest.jobs) {
        if (job.status !== 'laufend') continue
        await beende(job.runId)
        job.status = 'offen'
      }
      offen.manifest.status = 'running'
      await speichere(offen)
    }
    while (true) {
      if (offen) {
        await prozess(offen)
        if (await finalisiere(offen)) await archiviere(offen)
        offen = null
        continue
      }
      let naechste = await naechsteAnfrage()
      if (!naechste) {
        await schlaf(600)
        naechste = await naechsteAnfrage()
        if (!naechste) break
      }
      let run
      try {
        run = await neuenRun(naechste.anfrage, path.basename(naechste.datei, '.json'))
      } catch (fehler) {
        await rename(naechste.datei, `${naechste.datei}.fehler`).catch(() => {})
        console.log(`BLOCK: Auftrag verworfen (${fehler.message})`)
        continue
      }
      await anfrageStarten(run, naechste.datei)
      await prozess(run)
      if (await finalisiere(run)) await archiviere(run)
    }
    return 0
  } finally {
    await freigeben()
  }
}

async function submit(datei, blockierend) {
  const plan = JSON.parse(await readFile(path.resolve(ROOT, datei), 'utf8'))
  if (!Array.isArray(plan.jobs) || !plan.jobs.length) {
    console.log('BLOCK: Plan ohne jobs')
    return 2
  }
  const grund = planFehler(plan)
  if (grund) {
    console.log(`BLOCK: ${grund}`)
    return 2
  }
  await mkdir(INBOX, { recursive: true })
  const id = `${stamp()}-${zufall()}`
  const anfrage = path.join(INBOX, `${id}.json`)
  await writeFile(anfrage, `${JSON.stringify({ id, name: plan.name ?? id, jobs: plan.jobs }, null, 2)}\n`, 'utf8')
  let laeuft = await brunning()
  if (!laeuft) {
    const fd = openSync(LOG, 'a')
    const kind = spawn(process.execPath, [fileURLToPath(import.meta.url), '--daemon'], {
      cwd: ROOT,
      detached: true,
      stdio: ['ignore', fd, fd],
      windowsHide: true,
    })
    kind.unref()
    console.log(`REQUEST=${id}`)
    console.log(`DAEMON=${kind.pid}`)
    console.log(`LOG=${path.relative(ROOT, LOG)}`)
  } else {
    console.log(`REQUEST=${id}`)
    console.log('DAEMON=laeuft')
    await schlaf(700)
    if (!(await brunning()) && gibtEs(anfrage)) {
      const fd = openSync(LOG, 'a')
      const zweiter = spawn(process.execPath, [fileURLToPath(import.meta.url), '--daemon'], {
        cwd: ROOT,
        detached: true,
        stdio: ['ignore', fd, fd],
        windowsHide: true,
      })
      zweiter.unref()
    }
  }
  if (!blockierend) return 0
  const warteGrenze = Date.now() + Number(wert('--wait-timeout', '1800')) * 1000
  while (Date.now() < warteGrenze) {
    if (gibtEs(anfrage)) {
      await schlaf(1000)
      continue
    }
    const run = await runVonRequest(id)
    if (run && (run.status === 'success' || run.status === 'completed_with_errors')) {
      console.log(`RUN=${run.run}`)
      console.log(`STATUS=${run.status}`)
      return run.status === 'success' ? 0 : 1
    }
    await schlaf(1000)
  }
  console.log('TIMEOUT: Lauf nicht innerhalb der Wartezeit abgeschlossen')
  return 124
}

async function brunning() {
  if (!gibtEs(LOCK)) return false
  try {
    const { pid } = JSON.parse(await readFile(path.join(LOCK, 'pid.json'), 'utf8'))
    return pidLebt(pid)
  } catch {
    return false
  }
}

async function runVonRequest(id) {
  if (!gibtEs(RES)) return null
  for (const name of await readdir(RES)) {
    if (!/^\d+$/.test(name)) continue
    const datei = path.join(RES, name, 'manifest.json')
    if (!gibtEs(datei)) continue
    const manifest = JSON.parse(await readFile(datei, 'utf8'))
    if (manifest.request === id) return manifest
  }
  return null
}

async function status() {
  const offen = await neuesterOffener()
  if (!offen) {
    const n = await lastRun()
    const inbox = gibtEs(INBOX) ? (await readdir(INBOX)).filter((x) => x.endsWith('.json')).length : 0
    console.log(`KEIN_OFFENER_LAUF LAST_RUN=${n} INBOX=${inbox} DAEMON=${(await brunning()) ? 'laeuft' : 'aus'}`)
    return 0
  }
  const zaehler = (s) => offen.manifest.jobs.filter((j) => j.status === s).length
  console.log(`RUN=${offen.nummer} STATUS=${offen.manifest.status} COMMIT=${offen.manifest.commit}`)
  console.log(`OFFEN=${zaehler('offen')} LAEUFT=${zaehler('laufend')} OK=${zaehler('ok')} FEHLER=${zaehler('fehler')}`)
  return 0
}

if (nurStatus) {
  process.exitCode = await status()
} else if (submitPfad || planPfad) {
  process.exitCode = await submit(submitPfad || planPfad, warten || !submitPfad && !flagge('--detach'))
} else if (fortsetzen || daemonModus) {
  process.exitCode = await daemon()
} else {
  console.log('BLOCK: --submit <plan>, --plan <plan> [--wait], --resume, --daemon oder --status')
  process.exitCode = 2
}
