// CI-Schicht: Matrix als einen Plan an die zentrale Runtime uebergeben.
// Es gibt keinen zweiten Weg, der die zwei Worker oder die Key-Leases umgeht.
import { spawnSync } from 'node:child_process'
import { existsSync } from 'node:fs'
import { mkdir, readFile, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { ladeEnv } from './env.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
ladeEnv()
const BASE = path.join(ROOT, '.agents')
const SAMMLUNG = path.join(ROOT, 'artifacts', 'agents', 'ci')

const argv = process.argv.slice(2)
const wert = (name, vorgabe) => (argv.includes(name) ? argv[argv.indexOf(name) + 1] : vorgabe)
const matrixName = wert('--matrix', 'ci/matrix.json')
const kandidat = path.isAbsolute(matrixName) ? matrixName : path.join(BASE, matrixName)
const matrixPfad = !path.isAbsolute(matrixName) && !existsSync(kandidat) ? path.join(ROOT, matrixName) : kandidat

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

const planDatei = path.join(ziel, 'plan.json')
const plan = {
  name: matrix.name,
  jobs: (matrix.jobs ?? []).map((job) => ({
    rolle: job.rolle,
    modus: job.modus ?? 'check',
    felder: job.felder ?? {},
    env: job.env ?? {},
  })),
}
await writeFile(planDatei, `${JSON.stringify(plan, null, 2)}\n`, 'utf8')

const lauf = spawnSync(process.execPath, [path.join('.agents', 'ci', 'pipeline.mjs'), '--plan', planDatei], {
  cwd: ROOT,
  encoding: 'utf8',
})
const aus = `${lauf.stdout ?? ''}${lauf.stderr ?? ''}`
const runId = Number((aus.match(/^RUN=(\d+)$/m) ?? [])[1] ?? 0)
const status = (aus.match(/^STATUS=(\S+)$/m) ?? [])[1] ?? 'unbekannt'

let manifest = null
let runOrt = null
if (runId) {
  for (const ort of [path.join(BASE, 'agent_result', String(runId)), path.join(BASE, 'agent_result', 'jobs', String(runId))]) {
    try {
      manifest = JSON.parse(await readFile(path.join(ort, 'manifest.json'), 'utf8'))
      runOrt = ort
      break
    } catch {
      manifest = null
    }
  }
}

const jobs = (manifest?.jobs ?? []).map((job) => ({
  nr: job.nr,
  rolle: job.rolle,
  modus: job.modus,
  exit: job.exit,
  status: job.status,
  herkunft: job.herkunft,
  log: path.relative(ROOT, path.join(runOrt ?? path.join(BASE, 'agent_result', String(runId)), 'jobs', job.nr, 'run.log')),
}))
const gesamt = jobs.some((job) => job.status !== 'ok') || !runId ? 1 : 0
const summary = { matrix: matrix.name, run: runId || null, status, gesamt, jobs }
const summaryPfad = path.join(ziel, 'summary.json')
await writeFile(summaryPfad, `${JSON.stringify(summary, null, 2)}\n`, 'utf8')

console.log(`MATRIX=${matrix.name} RUN=${runId || '-'} STATUS=${status}`)
console.log(`SUMMARY=${path.relative(ROOT, summaryPfad)}`)
console.log(`GESAMT=${gesamt}`)
process.exit(gesamt)
