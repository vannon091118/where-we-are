// CI-Schicht: Matrix lesen, Jobs gleichzeitig starten, Artefakte sammeln, Gesamt-Exit liefern.
import { spawnSync } from 'node:child_process'
import { existsSync } from 'node:fs'
import { cp, mkdir, readFile, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { ladeEnv } from './env.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
ladeEnv()
const BASE = path.join(ROOT, '.agents')
const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')
const SAMMLUNG = path.join(ROOT, 'artifacts', 'agents', 'ci')

process.stdout.on('error', (fehler) => {
  if (fehler.code === 'EPIPE') process.exit(0)
})

const argv = process.argv.slice(2)
const wert = (name, vorgabe) => (argv.includes(name) ? argv[argv.indexOf(name) + 1] : vorgabe)
const flagge = (name) => argv.includes(name)

const matrixName = wert('--matrix', 'ci/matrix.json')
const matrixPfad = path.isAbsolute(matrixName) ? matrixName : path.join(BASE, matrixName)
const ciModus = flagge('--ci') || process.env.CI === 'true'
const sequenziell = flagge('--sequential') || flagge('--sequenziell')
const grenze = Number(wert('--timeout', '900')) * 1000

let matrix
try {
  matrix = JSON.parse(await readFile(matrixPfad, 'utf8'))
} catch (fehler) {
  console.log(`BLOCK: Matrix nicht lesbar: ${matrixName} (${fehler.message})`)
  process.exit(2)
}

const stamp = new Date().toISOString().replace(/[:.]/g, '-').slice(0, 19)
const ziel = path.join(SAMMLUNG, `${stamp}-${matrix.name}`)
await mkdir(ziel, { recursive: true })

function starte(job) {
  const argumente = [path.join('.agents', 'ci', 'run.mjs'), '--role', job.rolle, '--mode', job.modus ?? 'check']
  for (const [schluessel, wertigkeit] of Object.entries(job.felder ?? {})) argumente.push('--set', `${schluessel}=${wertigkeit}`)
  for (const [schluessel, wertigkeit] of Object.entries(job.env ?? {})) argumente.push('--env', `${schluessel}=${wertigkeit}`)
  const lauf = spawnSync(process.execPath, argumente, { cwd: ROOT, encoding: 'utf8' })
  const zeile = (lauf.stdout ?? '').split('\n').find((z) => z.startsWith('RUN=')) ?? ''
  return { runId: zeile.slice(4).trim() || null, startFehler: lauf.status === 0 ? '' : `${lauf.stdout ?? ''}${lauf.stderr ?? ''}` }
}

function beende(pid) {
  if (!pid) return
  try {
    if (process.platform === 'win32') spawnSync('taskkill', ['/PID', String(pid), '/T', '/F'], { stdio: 'ignore' })
    else process.kill(-pid, 'SIGKILL')
  } catch {
    // Prozess war schon beendet.
  }
}

async function pidVon(runId) {
  const datei = path.join(RUNS, runId, 'pid.json')
  if (!existsSync(datei)) return null
  try {
    return JSON.parse(await readFile(datei, 'utf8')).pid ?? null
  } catch {
    return null
  }
}

async function warte(ids, ende) {
  const offen = new Set(ids)
  const codes = new Map()
  while (offen.size && Date.now() < ende) {
    for (const id of [...offen]) {
      const datei = path.join(RUNS, id, 'exit.json')
      if (!existsSync(datei)) continue
      try {
        codes.set(id, JSON.parse(await readFile(datei, 'utf8')).exit)
      } catch {
        codes.set(id, 99)
      }
      offen.delete(id)
    }
    if (offen.size) await new Promise((ruhe) => setTimeout(ruhe, 120))
  }
  for (const id of offen) codes.set(id, 124)
  return codes
}

const beginn = Date.now()
const ergebnisse = matrix.jobs.map((job) => ({
  id: job.id,
  rolle: job.rolle,
  runId: null,
  exit: null,
  start: 0,
  dauerMs: 0,
  logBytes: 0,
  startFehler: '',
}))

const nummerVon = new Map(matrix.jobs.map((job, nummer) => [job, nummer]))

async function starteJob(job) {
  const platz = ergebnisse[nummerVon.get(job)]
  platz.start = Date.now()
  const lauf = starte(job)
  platz.runId = lauf.runId
  platz.startFehler = lauf.startFehler
  if (!lauf.runId) {
    platz.exit = 2
    platz.dauerMs = Date.now() - platz.start
  } else if (sequenziell || job.allein) {
    const codes = await warte([lauf.runId], Date.now() + grenze)
    platz.exit = codes.get(lauf.runId)
    platz.dauerMs = Date.now() - platz.start
    if (platz.exit === 124) beende(await pidVon(lauf.runId))
  }
}

for (const job of matrix.jobs.filter((eintrag) => eintrag.allein)) await starteJob(job)
for (const job of matrix.jobs.filter((eintrag) => !eintrag.allein)) await starteJob(job)

if (!sequenziell) {
  const offen = ergebnisse.filter((eintrag) => eintrag.runId && eintrag.exit === null)
  const codes = await warte(offen.map((eintrag) => eintrag.runId), Date.now() + grenze)
  for (const platz of offen) {
    platz.exit = codes.get(platz.runId)
    platz.dauerMs = Date.now() - platz.start
    if (platz.exit === 124) beende(await pidVon(platz.runId))
  }
}

for (const platz of ergebnisse) {
  if (!platz.runId) continue
  const ablage = path.join(ziel, platz.id)
  await cp(path.join(RUNS, platz.runId), ablage, { recursive: true, force: true })
  const protokoll = path.join(ablage, 'run.log')
  platz.logBytes = existsSync(protokoll) ? (await readFile(protokoll)).length : 0
  try {
    const meta = JSON.parse(await readFile(path.join(ablage, 'meta.json'), 'utf8'))
    const ende = JSON.parse(await readFile(path.join(ablage, 'exit.json'), 'utf8'))
    platz.dauerMs = new Date(ende.beendet) - new Date(meta.gestartet)
  } catch {
    platz.dauerMs = Date.now() - platz.start
  }
}
await cp(matrixPfad, path.join(ziel, 'matrix.json'), { force: true })

const dauerMs = Date.now() - beginn
const gesamt = ergebnisse.every((eintrag) => eintrag.exit === 0) ? 0 : 1
const summary = {
  name: matrix.name,
  ci: ciModus,
  sequenziell,
  start: new Date(beginn).toISOString(),
  dauerMs,
  gesamt,
  jobs: ergebnisse,
}
const summaryPfad = path.join(ziel, 'summary.json')
await writeFile(summaryPfad, `${JSON.stringify(summary, null, 2)}\n`, 'utf8')

console.log(`MATRIX=${matrix.name} JOBS=${ergebnisse.length} MODUS=${sequenziell ? 'sequenziell' : 'parallel'} CI=${ciModus}`)
console.log('| Job | Rolle | Exit | Dauer ms | Log-Bytes |')
console.log('|---|---|---:|---:|---:|')
for (const platz of ergebnisse) {
  console.log(`| ${platz.id} | ${platz.rolle} | ${platz.exit} | ${platz.dauerMs} | ${platz.logBytes} |`)
}
for (const platz of ergebnisse) {
  if (platz.startFehler) console.log(`STARTFEHLER ${platz.id}: ${platz.startFehler.trim().split('\n')[0]}`)
}
console.log(`DAUER_MS=${dauerMs}`)
console.log(`SUMMARY=${path.relative(ROOT, summaryPfad).split(path.sep).join('/')}`)
console.log(`GESAMT=${gesamt}`)
process.exitCode = gesamt
