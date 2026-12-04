// Komposition der Agenten-Runtime: verdrahtet Run-Store, Job-Ausführung,
// Scheduler, Finalizer und CLI. Hier liegt keine Job-, Lease- oder
// Archivierungslogik, nur die Reihenfolge der Owner.
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { randomUUID } from 'node:crypto'
import { ladeEnv, schluessel } from './env.mjs'
import { korrekturHinweis, ladeVertrag, pruefeAusgabe } from './contract.mjs'
import { gibFrei, leseStatus } from './checkpoint.mjs'
import { dateiHash, naechsteReview, queueAbschliessen, requestLoeschen, requestSetzen, reviewVorhanden } from './reviews.mjs'
import { naechsteNebenarbeit } from './nebenarbeit.mjs'
import { seitenlauf } from './prozess.mjs'
import { pruefeLease } from './leases.mjs'
import { checkpointPolicy } from './checkpoint-policy.mjs'
import { checkpointCommands } from './checkpoint-commands.mjs'
import { reviewBatch } from './review-batch.mjs'
import { statusReport } from './status-report.mjs'
import { zyklusPlan } from './zyklus-plan.mjs'
import { jobPlan } from './job-plan.mjs'
import { runStore } from './run-store.mjs'
import { scheduler } from './scheduler.mjs'
import { jobRuntime } from './job-runtime.mjs'
import { finalizer } from './finalize.mjs'
import { daemonAktiv, parseArgs, runCli } from './cli.mjs'

ladeEnv()
const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
const BASE = path.join(ROOT, '.agents_factory')
const RES = path.join(BASE, 'agent_result')
const ARCHIV = path.join(RES, 'jobs')
const ARCHIV_KEEP = Number(process.env.AGENT_RESULT_KEEP || '5')
const ARCHIV_MAX = Number.isInteger(ARCHIV_KEEP) && ARCHIV_KEEP > 0 ? ARCHIV_KEEP : 5
const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')
const INBOX = path.join(BASE, 'inbox')
const KEYS = path.join(BASE, 'keys')
const LOCK = path.join(BASE, 'runtime.lock')
const AGENTS = path.join(ROOT, 'AGENTS.md')
const LOG = path.join(ROOT, 'artifacts', 'agents', 'runtime.log')

const MAX_WORKER = Number(process.env.AGENT_MAX_WORKERS || '2')
const MAX_TIEFE = Number(process.env.AGENT_MAX_TIEFE || '12')
const MAX_JOBS = Number(process.env.AGENT_MAX_JOBS || '100')
const TOKEN = randomUUID()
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
  'post-commit',
  'evil-twin',
  'red-team',
  'static-analyst',
  'test-agent',
  'export-mapper',
  'function-mapper',
  'distill',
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
  'evil-twin',
  'red-team',
  'static-analyst',
  'test-agent',
  'export-mapper',
  'function-mapper',
])

const opt = parseArgs(process.argv.slice(2))
const fortsetzen = opt.fortsetzen

const { neuerJob, neueJobs, distillJob, planFehler, handoffsAus, handoffPruefung, skillsFuer, handoffFaehig } = jobPlan({ ROOT, BASE, ROLLEN, HANDOFF_ZIELE, MAX_JOBS, MAX_TIEFE })

const { lastRun, setLastRun, speichere, lockGehoertMir, sperre, freigeben, archiviere, archiviereAbgeschlossene, neuesterOffener, jobVerzeichnis, pidLebt, neuenRun, fehlerSatz, flachZuJobs } = runStore({ AGENTS, RES, RUNS, ARCHIV, LOCK, LOG, TOKEN, ARCHIV_MAX, planFehler, neueJobs })

const brunning = () => daemonAktiv(LOCK, pidLebt)

const policy = checkpointPolicy({ ROOT, RUNS, jobVerzeichnis, speichere })
const { status1Herkunft, status1GehoertZuRun, modellGestartet, checkpointPruefen } = policy
const { sammleReviewPfade, reviewsAbarbeiten } = reviewBatch({ naechsteReview, dateiHash, queueAbschliessen, seitenlauf })
let finalisiere = null
const { quittieren, quarantaene } = checkpointCommands({
  ROOT,
  RES,
  RUNS,
  LOG,
  neuesterOffener,
  finalisiere: (...args) => finalisiere(...args),
  checkpointPruefen,
  status1Herkunft,
  status1GehoertZuRun,
  brunning,
  sperre,
  freigeben,
  pidLebt,
  requestLoeschen,
})
const status = statusReport({ RES, INBOX, neuesterOffener, lastRun, brunning, leseStatus })

// Der letzte Job eines Laufs mit Modellarbeit ist immer die Destillation.
const { raeumeLeases, freieLeases, arbeite, beende } = jobRuntime({
  ROOT, BASE, RUNS, KEYS, LOG, MAX_WORKER,
  speichere, lockGehoertMir, jobVerzeichnis, fehlerSatz, flachZuJobs,
  neuerJob, skillsFuer, handoffsAus, handoffPruefung, handoffFaehig,
  pruefeAusgabe, ladeVertrag, korrekturHinweis, schluessel, pruefeLease, pidLebt,
})

const { prozess } = scheduler({
  MAX_WORKER, MAX_JOBS, LOG,
  lockGehoertMir, speichere, reviewVorhanden, arbeite,
  flachZuJobs, distillJob, sammleReviewPfade, seitenlauf,
  naechsteNebenarbeit, fehlerSatz, jobVerzeichnis, freieLeases,
})

const fin = finalizer({
  LOG, INBOX, speichere, lastRun, setLastRun, gibFrei,
  checkpointPruefen, modellGestartet, requestLoeschen, requestSetzen,
  prozess, neuenRun, archiviere, archiviereAbgeschlossene, neuesterOffener,
  sperre, freigeben, beende, raeumeLeases, leseStatus, fortsetzen,
})
finalisiere = fin.finalisiere
const daemon = fin.daemon

process.exitCode = await runCli({
  opt, ROOT, INBOX, LOG, LOCK, entry: fileURLToPath(import.meta.url),
  planFehler, zyklusPlan, quittieren, quarantaene, reviewsAbarbeiten,
  status, daemon, pidLebt,
})
