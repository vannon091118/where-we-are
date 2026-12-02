// Asynchrone Agenten-Runtime: Inbox, Daemon-Lock, zwei Worker, Key-Leases,
// validierte Handoffs, unveraenderliche Job-Ergebnisse und genau ein Commit.
import { spawn, spawnSync } from 'node:child_process'
import { closeSync, existsSync, openSync, readFileSync } from 'node:fs'
import { appendFile, cp, mkdir, readFile, readdir, rename, rm, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { randomUUID } from 'node:crypto'
import { ladeEnv, schluessel } from './env.mjs'
import { stamp } from './util.mjs'
import { korrekturHinweis, ladeVertrag, pruefeAusgabe } from './contract.mjs'
import { beginneModelllauf, gibFrei, hashTodos, leseStatus, leseTodos, normalisiereTodos } from './checkpoint.mjs'
import { dateiHash, naechsteReview, queueAbschliessen, requestLoeschen, requestSetzen } from './reviews.mjs'
import { naechsteNebenarbeit } from './nebenarbeit.mjs'
import { seitenlauf } from './prozess.mjs'
import { pruefeLease } from './leases.mjs'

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

const argv = process.argv.slice(2)
const wert = (name, vorgabe) => (argv.includes(name) ? argv[argv.indexOf(name) + 1] : vorgabe)
const flagge = (name) => argv.includes(name)
const planPfad = wert('--plan', '')
const submitPfad = wert('--submit', '')
const zyklusAufgabe = wert('--zyklus', '')
const fortsetzen = flagge('--resume')
const nurStatus = flagge('--status')
// Wird am Dateiende ausgewertet; reviewsAbarbeiten() ist dort definiert.
const nurReview = flagge('--review')
const daemonModus = flagge('--daemon')

const zufall = () => Math.random().toString(36).slice(2, 8)
const gibtEs = (p) => existsSync(p)

async function lastRun() {
  const text = await readFile(AGENTS, 'utf8')
  const treffer = text.match(/^Last run:\s*(\d+)\s*$/m)
  return treffer ? Number(treffer[1]) : 0
}

async function hoechsteRunNummer() {
  let hoechste = await lastRun()
  for (const basis of [RES, ARCHIV]) {
    if (!gibtEs(basis)) continue
    for (const name of await readdir(basis)) {
      if (/^\d+$/.test(name)) hoechste = Math.max(hoechste, Number(name))
    }
  }
  return hoechste
}

async function setLastRun(nummer) {
  const text = await readFile(AGENTS, 'utf8')
  const neu = text.replace(/^Last run:[ \t]*\d+[ \t]*$/m, `Last run: ${nummer}`)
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
      // Ein eigener, nicht umbenannter Versuch darf nicht liegen bleiben.
      await rm(`${LOCK}.tmp-${process.pid}`, { recursive: true, force: true }).catch(() => {})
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
  await mkdir(path.dirname(LOG), { recursive: true })
  const ziel = path.join(ARCHIV, String(run.nummer))
  if (gibtEs(ziel)) {
    await appendFile(LOG, `${new Date().toISOString()} ARCHIV_BLOCK ziel existiert: ${ziel}\n`).catch(() => {})
    return false
  }
  try {
    await rename(run.pfad, ziel)
  } catch (fehler) {
    await appendFile(LOG, `${new Date().toISOString()} ARCHIV_FALLBACK ${run.pfad} -> ${ziel}: ${fehler.message}\n`).catch(() => {})
    await cp(run.pfad, ziel, { recursive: true, force: true })
    const quelle = await readFile(path.join(run.pfad, 'manifest.json'), 'utf8')
    const kopie = await readFile(path.join(ziel, 'manifest.json'), 'utf8')
    if (quelle !== kopie) throw new Error('Archivkopie ist unvollstaendig')
    await rm(run.pfad, { recursive: true, force: true, maxRetries: 5, retryDelay: 300 })
    await appendFile(LOG, `${new Date().toISOString()} ARCHIV_FALLBACK_OK ${ziel}\n`).catch(() => {})
  }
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
    } catch (fehler) {
      await mkdir(path.dirname(LOG), { recursive: true }).catch(() => {})
      await appendFile(LOG, `${new Date().toISOString()} ARCHIV_FEHLER ${pfad}: ${fehler.message}\n`).catch(() => {})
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

function jobVerzeichnis(run, job) {
  if (!job) return path.join(run.pfad, 'jobs', '000')
  return job.flach ? run.pfad : path.join(run.pfad, 'jobs', job.nr)
}

async function aktualisiereMeta(ziel, job) {
  const datei = path.join(ziel, 'meta.json')
  if (!gibtEs(datei)) return
  try {
    const meta = JSON.parse(await readFile(datei, 'utf8'))
    meta.contract = job.contract
    meta.versuche = job.contract?.versuche ?? meta.versuche
    await writeFile(datei, `${JSON.stringify(meta, null, 2)}\n`, 'utf8')
  } catch (fehler) {
    await appendFile(LOG, `${new Date().toISOString()} META_FEHLER ${datei}: ${fehler.message}\n`).catch(() => {})
  }
}

// Garantiert den kanonischen Fuenf-Datei-Satz auch dann, wenn ein Job nie
// regulaer gestartet oder waehrend der Ausfuehrung abgebrochen wurde.
async function fehlerSatz(ziel, job, runId, text, exit) {
  await mkdir(ziel, { recursive: true })
  const jobDatei = path.join(ziel, 'job.json')
  if (!gibtEs(jobDatei)) {
    const anfrage = {
      rolle: job.rolle,
      modus: job.modus,
      felder: job.felder ?? {},
      kontext: job.kontext ?? '',
      kontextQuelle: job.kontextQuelle ?? '',
      herkunft: job.herkunft ?? null,
      dependsOn: job.dependsOn ?? [],
      kette: job.kette ?? [],
      flach: Boolean(job.flach),
      freigaben: job.freigaben ?? [],
      korrektur: job.korrektur ?? '',
      skills: job.skills ?? [],
      contract: job.contract ?? null,
    }
    await writeFile(jobDatei, `${JSON.stringify(anfrage, null, 2)}\n`, 'utf8')
  }
  await writeFile(path.join(ziel, 'result.md'), text, 'utf8')
  const logDatei = path.join(ziel, 'run.log')
  const logZeile = `${new Date().toISOString()} RUNTIME-FEHLER exit=${exit}\n`
  if (gibtEs(logDatei)) await appendFile(logDatei, logZeile, 'utf8').catch(() => {})
  else await writeFile(logDatei, logZeile, 'utf8')
  job.exit = exit
  if (!job.contract) job.contract = { ok: false, status: 'blocked', grund: 'Runtime-Fehler', versuche: 0 }
  await writeFile(path.join(ziel, 'exit.json'), `${JSON.stringify({ exit, runId, contract: job.contract }, null, 2)}\n`, 'utf8')
  const metaDatei = path.join(ziel, 'meta.json')
  let meta = {}
  if (gibtEs(metaDatei)) {
    try {
      meta = JSON.parse(await readFile(metaDatei, 'utf8'))
    } catch {
      meta = {}
    }
  }
  meta = {
    ...meta,
    rolle: job.rolle,
    id: meta.id ?? runId ?? null,
    modus: job.modus,
    skills: job.skills ?? [],
    freigaben: job.freigaben ?? [],
    contract: job.contract,
    herkunft: job.herkunft ?? null,
    kette: job.kette ?? [],
    gestartet: meta.gestartet ?? new Date().toISOString(),
    beendet: new Date().toISOString(),
    exit,
  }
  await writeFile(metaDatei, `${JSON.stringify(meta, null, 2)}\n`, 'utf8')
}

// Ein Ein-Job-Run startet flach. Kommt per Handoff ein zweiter Job hinzu,
// wandert der erste kanonische Satz nach jobs/<nr>/, damit die Ablage eindeutig bleibt.
async function flachZuJobs(run, job) {
  if (!job.flach) return ''
  const ziel = path.join(run.pfad, 'jobs', job.nr)
  const jobQuelle = path.join(run.pfad, 'job.json')
  let originalJob = null
  const bewegt = []
  const verschiebe = async (quelle, datei) => {
    try {
      await rename(quelle, datei)
    } catch {
      await cp(quelle, datei, { force: true })
      await rm(quelle, { force: true })
    }
  }
  try {
    originalJob = gibtEs(jobQuelle) ? await readFile(jobQuelle, 'utf8') : null
    await mkdir(ziel, { recursive: true })
    for (const name of ['job.json', 'result.md', 'run.log', 'exit.json', 'meta.json', 'pid.json', 'check.sh']) {
      const quelle = path.join(run.pfad, name)
      if (!gibtEs(quelle)) continue
      const datei = path.join(ziel, name)
      if (gibtEs(datei)) throw new Error(`Ziel existiert bereits: ${name}`)
      await verschiebe(quelle, datei)
      bewegt.push([quelle, datei])
    }
    const jobDatei = path.join(ziel, 'job.json')
    if (gibtEs(jobDatei)) {
      const daten = JSON.parse(await readFile(jobDatei, 'utf8'))
      daten.flach = false
      await writeFile(jobDatei, `${JSON.stringify(daten, null, 2)}\n`, 'utf8')
    }
    job.flach = false
    try {
      await speichere(run)
    } catch (fehler) {
      job.flach = true
      throw fehler
    }
    return ''
  } catch (fehler) {
    job.flach = true
    for (const [quelle, datei] of bewegt.reverse()) {
      if (!gibtEs(datei)) continue
      try {
        await verschiebe(datei, quelle)
      } catch {
        // Rollback best effort: der urspruengliche Fehler bleibt sichtbar.
      }
    }
    if (originalJob && gibtEs(jobQuelle)) {
      await writeFile(jobQuelle, originalJob, 'utf8').catch(() => {})
    }
    return `Layoutmigration fehlgeschlagen: ${fehler.message}`
  }
}

// Ein Job hat genau eine Form; jede Stelle, die einen anlegt, fuellt nur abweichende Felder.
function neuerJob(werte) {
  return {
    nr: '001',
    rolle: '',
    modus: 'llm',
    felder: {},
    env: {},
    status: 'offen',
    herkunft: null,
    flach: false,
    freigaben: [],
    skills: [],
    kontext: '',
    kontextQuelle: '',
    kette: [],
    dependsOn: [],
    contract: null,
    korrektur: false,
    handoffFehler: [],
    tiefe: 0,
    runId: null,
    key: null,
    exit: null,
    handoffs: [],
    schluessel: null,
    automatisch: false,
    quellen: [],
    ...werte,
  }
}

function neueJobs(jobs, tiefe, herkunft) {
  return jobs.map((job, i) =>
    neuerJob({
      nr: String(i + 1).padStart(3, '0'),
      rolle: job.rolle,
      modus: job.modus ?? 'llm',
      felder: job.felder ?? {},
      env: job.env ?? {},
      herkunft: herkunft ?? null,
      flach: jobs.length === 1,
      freigaben: Array.isArray(job.freigaben) ? job.freigaben : [],
      skills: skillsFuer(job.rolle),
      dependsOn: job.dependsOn ?? [],
      tiefe,
    }),
  )
}

function planFehler(plan) {
  if ((plan.jobs ?? []).length > MAX_JOBS - 1) return `Plan mit ${plan.jobs.length} Jobs laesst keinen Platz fuer die Destillation (max. ${MAX_JOBS - 1})`
  const nummern = new Set((plan.jobs ?? []).map((_, i) => String(i + 1).padStart(3, '0')))
  for (const [i, job] of (plan.jobs ?? []).entries()) {
    if (!ROLLEN.has(job.rolle)) return `unbekannte Rolle ${job.rolle}`
    if (job.rolle === 'distill') return 'distill wird automatisch angehaengt und darf nicht im Plan stehen'
    // Ein unbekannter Modus wuerde das Checkpoint-Gate ueberspringen.
    if (job.modus !== undefined && job.modus !== 'llm' && job.modus !== 'check') return `unbekannter Modus fuer ${job.rolle}: ${job.modus}`
    if (job.freigaben !== undefined && !Array.isArray(job.freigaben)) return `Freigaben fuer ${job.rolle} sind kein Array`
    const unbekannt = (job.freigaben ?? []).filter((x) => x !== 'tests' && x !== 'scripts')
    if (unbekannt.length) return `unbekannte Freigabe: ${unbekannt.join(', ')}`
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
  let nummer = (await hoechsteRunNummer()) + 1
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
    checkpoint: { phase: 'none', todoHash: null, todos: [], report: null, seit: null, fehlt: [] },
    jobs: neueJobs(plan.jobs, 0, null),
  }
  const run = { nummer, pfad, manifest }
  await speichere(run)
  return run
}

function handoffsAus(text) {
  const liste = []
  const fehler = []
  for (const zeile of String(text).split(/\r?\n/)) {
    const treffer = zeile.match(/^HANDOFF\s+(\{.*\})\s*$/)
    if (!treffer) continue
    try {
      const h = JSON.parse(treffer[1])
      if (!h || typeof h !== 'object' || !h.rolle) {
        fehler.push(`HANDOFF ohne Rolle: ${zeile.slice(0, 120)}`)
        continue
      }
      liste.push({ rolle: h.rolle, modus: h.modus ?? 'llm', felder: h.felder ?? {}, env: h.env, kontext: h.kontext, freigaben: h.freigaben })
    } catch {
      fehler.push(`HANDOFF-JSON ungueltig: ${zeile.slice(0, 120)}`)
    }
  }
  return { liste, fehler }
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
  'evil-twin',
  'red-team',
  'static-analyst',
  'test-agent',
  'export-mapper',
  'function-mapper',
])

function skillsFuer(rolle) {
  try {
    const text = readFileSync(path.join(BASE, 'roles', `${rolle}.txt`), 'utf8')
    return [...text.matchAll(/^SKILLS:\s*(.+)$/gm)].flatMap((treffer) => treffer[1].split(',').map((p) => p.trim()).filter(Boolean))
  } catch {
    return []
  }
}

function pflichtfelder(rolle) {
  try {
    const text = readFileSync(path.join(BASE, 'roles', `${rolle}.txt`), 'utf8')
    return [...text.matchAll(/\{\{([a-zA-Z0-9_]+)\}\}/g)].map((t) => t[1]).filter((k) => k !== 'Skillinhalt')
  } catch {
    return []
  }
}

function handoffPruefung(run, job, h) {
  if (!HANDOFF_FAEHIG.has(job.rolle)) return `Rolle ${job.rolle} darf keine Handoffs senden`
  if (!ROLLEN.has(h.rolle)) return `unbekannte Rolle ${h.rolle}`
  if (!HANDOFF_ZIELE.has(h.rolle)) return `Rolle ${h.rolle} ist kein Handoff-Ziel`
  if (h.modus !== 'check' && h.modus !== 'llm') return `ungueltiger Modus ${h.modus}`
  if (h.modus === 'check') return 'Handoff darf keinen check-Modus anfordern; das ist nur dem Main-Agent-Plan erlaubt'
  if (h.freigaben) return 'Handoff darf keine Main-Freigaben setzen'
  if (h.kontext !== undefined && typeof h.kontext !== 'string') return 'Handoff-Kontext ist kein String'
  if (h.kontext && h.kontext.length > 12000) return `Handoff-Kontext > 12000 Zeichen`
  if (!h.felder || typeof h.felder !== 'object' || Array.isArray(h.felder)) return 'Handoff-Felder fehlen oder sind kein Objekt'
  const leer = pflichtfelder(h.rolle).filter((k) => !String(h.felder[k] ?? '').trim())
  if (leer.length) return `Pflichtfelder fehlen: ${leer.join(', ')}`
  const skills = skillsFuer(h.rolle)
  if (!skills.length) return `Rolle ${h.rolle} hat keinen Skill`
  if (skills.some((p) => !existsSync(path.join(ROOT, p)))) return `Skill fehlt: ${skills.join(', ')}`
  if (h.env !== undefined) return 'Handoff darf keine Umgebung setzen'
  if (job.tiefe + 1 > MAX_TIEFE) return `Handoff-Tiefe ${job.tiefe + 1} > ${MAX_TIEFE}`
  if (run.manifest.jobs.length >= MAX_JOBS - 1) return `Job-Obergrenze ${MAX_JOBS} erreicht; ein Platz bleibt fuer die Destillation`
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
      const { pid } = JSON.parse(await readFile(datei, 'utf8'))
      if (!pidLebt(pid)) await rm(datei, { force: true })
    } catch {
      await rm(datei, { force: true })
    }
  }
}

async function freierKey() {
  await mkdir(KEYS, { recursive: true })
  await raeumeLeases()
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

// Freie Leases ohne zu belegen: Grundlage fuer das WAITING_FOR_EVENT-Ereignis.
async function freieLeases() {
  await mkdir(KEYS, { recursive: true })
  const anzahl = Math.max(1, (await schluessel().catch(() => [])).length)
  let frei = 0
  for (let i = 0; i < Math.min(anzahl, MAX_WORKER); i += 1) {
    if (pruefeLease(path.join(KEYS, `key-${i}.lock`)) === 'frei') frei += 1
  }
  return frei
}

async function starte(run, job, env) {
  const aufgeloest = {}
  for (const [k, roh] of Object.entries(job.felder ?? {})) {
    let v = String(roh)
    for (const treffer of [...v.matchAll(/\{\{job:(\d{3})\}\}/g)]) {
      const vor = run.manifest.jobs.find((j) => j.nr === treffer[1])
      const datei = path.join(jobVerzeichnis(run, vor), 'result.md')
      const inhalt = gibtEs(datei) ? await readFile(datei, 'utf8') : ''
      v = v.replaceAll(treffer[0], inhalt)
    }
    aufgeloest[k] = v
  }
  const kontextTeile = []
  if (job.kontext) kontextTeile.push(job.kontext)
  else if (job.herkunft) {
    const vor = run.manifest.jobs.find((j) => j.nr === job.herkunft)
    const vorgaenger = path.join(jobVerzeichnis(run, vor), 'result.md')
    if (gibtEs(vorgaenger)) kontextTeile.push(await readFile(vorgaenger, 'utf8'))
  }
  const kontext = kontextTeile.join('\n\n---\n\n')
  const payload = path.join(jobVerzeichnis(run, job), 'job.json')
  await writeFile(
    payload,
    `${JSON.stringify({ rolle: job.rolle, modus: job.modus, felder: aufgeloest, kontext, kontextQuelle: job.kontext ? 'handoff' : (job.herkunft ? 'vorgaenger' : ''), herkunft: job.herkunft ?? null, dependsOn: job.dependsOn ?? [], kette: job.kette ?? [], flach: job.flach ?? false, freigaben: job.freigaben ?? [], korrektur: job.korrekturHinweis ?? '', skills: job.skills, contract: { path: '.agents_factory/contracts/output.json', version: 1 } }, null, 2)}\n`,
    'utf8',
  )
  const argumente = [path.join('.agents_factory', 'ci', 'run.mjs'), '--role', job.rolle, '--mode', job.modus, '--payload', path.relative(ROOT, payload)]
  for (const [k, v] of Object.entries(env)) argumente.push('--env', `${k}=${v}`)
  return new Promise((fertig) => {
    const kind = spawn(process.execPath, argumente, { cwd: ROOT, windowsHide: true, env: { ...process.env, AGENT_SYNC: '1' } })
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

async function pruefeVertrag(text, rolle) {
  return pruefeAusgabe(text, rolle, await ladeVertrag(BASE))
}

async function arbeite(run, job) {
  if (run.abgeschlossen) return
  if (!(await lockGehoertMir())) return
  job.status = 'laufend'
  const ziel = jobVerzeichnis(run, job)
  await mkdir(ziel, { recursive: true })
  const lease = await freierKey()
  if (!lease) {
    // Kein Lease ist kein Fehler, sondern ein Ereignis-Zustand. Der Scheduler
    // weckt den Job, sobald ein Lease frei wird.
    job.status = 'WAITING_FOR_EVENT'
    job.wartetAuf = 'lease'
    job.seit = new Date().toISOString()
    await speichere(run)
    return
  }
  job.key = lease.index
  job.gestartet = new Date().toISOString()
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
      await fehlerSatz(ziel, job, null, `START FEHLGESCHLAGEN\n\n${aus}\n`, 2)
      return
    }
    const laufDir = path.join(RUNS, runId)
    // AGENT_SYNC: run.mjs kehrt erst zurueck, wenn der Modellprozess beendet ist.
    // starte() wartet auf 'close'; hier wird nur noch die Exit-Datei gelesen.
    // Fehlt sie, bleibt es beim Fehlercode 99 statt bei einer Warteschleife.
    let exit = 99
    if (gibtEs(path.join(laufDir, 'exit.json'))) {
      try {
        exit = JSON.parse(await readFile(path.join(laufDir, 'exit.json'), 'utf8')).exit ?? 99
      } catch {
        exit = 99
      }
    } else {
      await appendFile(LOG, `${new Date().toISOString()} JOB_OHNE_EXIT ${runId}\n`).catch(() => {})
    }
    const quelle = path.join(ziel, 'result.md')
    const frisch = gibtEs(quelle)
    if (job.status === 'fehler' || !(await lockGehoertMir())) return
    let text = frisch ? await readFile(quelle, 'utf8') : ''
    const ohneErgebnis = exit === 0 && !frisch
    if (!text) {
      await writeFile(path.join(ziel, 'result.md'), `EXIT=${exit}\n(kein Ergebnis)\n`, 'utf8')
      text = ''
    }
    if (!gibtEs(path.join(ziel, 'run.log')) && gibtEs(path.join(laufDir, 'run.log'))) {
      await cp(path.join(laufDir, 'run.log'), path.join(ziel, 'run.log'), { force: true })
    }
    if (job.modus === 'llm' && exit === 0 && !ohneErgebnis) {
      const vertrag = await pruefeVertrag(text, job.rolle)
      job.contract = {
        ok: vertrag.ok,
        status: vertrag.status ?? null,
        grund: vertrag.grund ?? null,
        versuche: (job.contract?.versuche ?? 0) + 1,
      }
      if (!vertrag.ok && vertrag.format && !job.korrektur) {
        job.korrektur = true
        job.korrekturHinweis = korrekturHinweis(vertrag.grund, job.rolle)
        job.status = 'offen'
        job.exit = null
        job.runId = null
        await rm(path.join(ziel, 'exit.json'), { force: true }).catch(() => {})
        await speichere(run)
        return
      }
      if (!vertrag.ok) {
        job.status = 'fehler'
        job.exit = vertrag.format ? 95 : 96
        await aktualisiereMeta(ziel, job)
        await writeFile(path.join(ziel, 'exit.json'), `${JSON.stringify({ exit: job.exit, runId, contract: job.contract }, null, 2)}\n`, 'utf8')
        await speichere(run)
        return
      }
    }
    if (job.modus === 'check' && frisch) {
      const vertrag = await pruefeVertrag(text, job.rolle)
      job.contract = {
        ok: vertrag.ok,
        status: vertrag.status ?? null,
        grund: vertrag.grund ?? null,
        versuche: 1,
      }
      if (vertrag.format) {
        job.status = 'fehler'
        job.exit = 95
        await aktualisiereMeta(ziel, job)
        await writeFile(path.join(ziel, 'exit.json'), `${JSON.stringify({ exit: job.exit, runId, contract: job.contract }, null, 2)}\n`, 'utf8')
        await speichere(run)
        return
      }
    }
    if (job.modus === 'llm' && frisch && exit !== 0) {
      const vertrag = await pruefeVertrag(text, job.rolle)
      let versuche = job.correktur ? 2 : 1
      try {
        versuche = JSON.parse(await readFile(path.join(ziel, 'meta.json'), 'utf8')).versuche ?? versuche
      } catch {
        // Meta fehlt: Korrekturstand aus dem Pipeline-Job bleibt.
      }
      job.contract = {
        ok: vertrag.ok,
        status: vertrag.status ?? null,
        grund: vertrag.grund ?? null,
        versuche,
      }
    }
    await aktualisiereMeta(ziel, job)
    await writeFile(path.join(ziel, 'exit.json'), `${JSON.stringify({ exit, runId, contract: job.contract }, null, 2)}\n`, 'utf8')
    job.exit = exit
    job.status = exit === 0 && !ohneErgebnis ? 'ok' : 'fehler'
    if (run.abgeschlossen) return
    if (HANDOFF_FAEHIG.has(job.rolle)) {
      const { liste: handoffs, fehler: handoffFehler } = handoffsAus(text)
      if (handoffFehler.length) job.handoffFehler = [...(job.handoffFehler ?? []), ...handoffFehler]
      for (const h of handoffs) {
        const grund = handoffPruefung(run, job, h)
        if (grund) {
          job.handoffFehler = [...(job.handoffFehler ?? []), `${h.rolle}: ${grund}`]
          continue
        }
        const layoutFehler = await flachZuJobs(run, job)
        if (layoutFehler) {
          job.handoffFehler = [...(job.handoffFehler ?? []), `${h.rolle}: ${layoutFehler}`]
          continue
        }
        run.manifest.jobs.push(
          neuerJob({
            nr: String(run.manifest.jobs.length + 1).padStart(3, '0'),
            rolle: h.rolle,
            modus: h.modus,
            felder: h.felder,
            env: h.env ?? {},
            herkunft: job.nr,
            skills: skillsFuer(h.rolle),
            kontext: h.kontext ?? '',
            kontextQuelle: h.kontext ? 'handoff' : 'vorgaenger',
            kette: [...(job.kette ?? []), job.nr],
            dependsOn: [job.nr],
            tiefe: job.tiefe + 1,
            schluessel: h.schluessel,
          }),
        )
        job.handoffs.push(h.rolle)
      }
    }
  } catch (fehler) {
    job.status = 'fehler'
    await fehlerSatz(ziel, job, job.runId, `RUNTIME-FEHLER ${fehler.message}\n`, 99).catch(async (schreibfehler) => {
      await appendFile(LOG, `${new Date().toISOString()} FEHLERSATZ_FEHLER ${ziel}: ${schreibfehler.message}\n`).catch(() => {})
    })
  } finally {
    job.beendet = new Date().toISOString()
    await keyFrei(lease)
    await speichere(run)
  }
}

// Der letzte Job eines Laufs mit Modellarbeit ist immer die Destillation.
async function distillAnhaengen(run) {
  const jobs = run.manifest.jobs
  if (!jobs.length || jobs.length >= MAX_JOBS) return false
  if (!jobs.some((j) => j.modus === 'llm')) return false
  if (jobs.some((j) => j.rolle === 'distill')) return false
  if (jobs.some((j) => j.status === 'offen' || j.status === 'laufend' || j.status === 'WAITING_FOR_EVENT')) return false
  if (jobs.length === 1 && jobs[0].flach) {
    const fehler = await flachZuJobs(run, jobs[0])
    if (fehler) throw new Error(fehler)
  }
  const kopf = [
    `Destilliere Run ${run.nummer}. Alle vorherigen Jobs sind beendet; ihre Ergebnisse stehen unten.`,
    '',
  ]
  const teile = jobs.map((j) => `Job ${j.nr} (${j.rolle}): status=${j.status} exit=${j.exit ?? 'null'}\n{{job:${j.nr}}}\n`)
  run.manifest.jobs.push(
    neuerJob({
      nr: String(jobs.length + 1).padStart(3, '0'),
      rolle: 'distill',
            felder: { auftrag: [...kopf, ...teile].join('\n') },
      skills: skillsFuer('distill'),
      quellen: jobs.map((j) => j.nr),
      automatisch: true,
    }),
  )
  await speichere(run)
  return true
}

// Ein Distill-Anhang, ein Fehlerpfad: die drei Aufrufstellen teilen sich diese
// Funktion, statt denselben try/catch-Block zu kopieren.
async function versucheDistill(run) {
  try {
    return await distillAnhaengen(run)
  } catch (fehler) {
    run.manifest.distillFehler = fehler.message
    await appendFile(LOG, `${new Date().toISOString()} DISTILL_FEHLER ${fehler.message}\n`).catch(() => {})
    await speichere(run).catch(() => {})
    return false
  }
}

// Slot B: genau eine Nebenaufgabe, Review vor Hygiene vor Fallback. stdout und
// stderr werden als Dateien abgelegt und im Manifest registriert.
async function nebenbahn(run) {
  const ordner = path.join(run.pfad, 'nebenbahn')
  await mkdir(ordner, { recursive: true })
  const art = run.manifest.nebenbahn?.art ?? naechsteNebenarbeit(run)
  const berichte = {}
  const ausfuehren = async (name, programm, argumente) => {
    const lauf = await seitenlauf(programm, argumente)
    await writeFile(path.join(ordner, `${name}.stdout.log`), lauf.stdout, 'utf8').catch(() => {})
    await writeFile(path.join(ordner, `${name}.stderr.log`), lauf.stderr, 'utf8').catch(() => {})
    return lauf
  }
  const reviews = []
  if (art === 'review') {
    for (let i = 0; ; i += 1) {
      const anfrage = naechsteReview()
      if (!anfrage) break
      if (dateiHash(anfrage.datei) !== anfrage.hash) {
        queueAbschliessen(anfrage)
        continue
      }
      const lauf = await ausfuehren(`review-${i + 1}`, 'review.mjs', [anfrage.pfad])
      reviews.push({ datei: anfrage.datei, exit: lauf.exit, stdout: lauf.stdout.trim().slice(0, 500) })
      if (lauf.exit === 2 || lauf.exit === 3 || lauf.exit === 4) break
    }
    berichte.verzeichnis = 'nebenbahn'
  } else if (art === 'hygiene') {
    const lauf = await ausfuehren('hygiene', 'hygiene.mjs', [run.pfad])
    berichte.hygiene = 'nebenbahn/hygiene.md'
    berichte.hygieneExit = lauf.exit
  } else {
    const lauf = await ausfuehren('fallback', 'hygiene.mjs', [run.pfad, 'fallback'])
    berichte.fallback = 'nebenbahn/fallback.md'
    berichte.fallbackExit = lauf.exit
  }
  return { art, reviews, ...berichte }
}

async function prozess(run) {
  const aktiv = new Set()
  for (;;) {
    if (!(await lockGehoertMir())) return
    await versucheDistill(run)
    // Slot B zuerst: reserviert eine der zwei Kapazitaeten, damit Nebenarbeit
    // parallel zum Hauptauftrag laeuft und nicht erst am Laufende.
    if (aktiv.size < MAX_WORKER && !run.manifest.nebenbahn?.erledigt) {
      // Vor den Hauptjobs reserviert: der Slot ist belegt, bevor der erste
      // Hauptagent startet; mainLoop prueft aktiv.size und fuellt nur den Rest.
      run.manifest.nebenbahn = { art: naechsteNebenarbeit(run), gestartet: new Date().toISOString(), erledigt: false }
      await speichere(run).catch(() => {})
      const seite = nebenbahn(run)
        .then((stand) => {
          run.manifest.nebenbahn = { ...run.manifest.nebenbahn, ...stand, erledigt: true }
        })
        .catch((fehler) => {
          run.manifest.nebenbahn = { ...run.manifest.nebenbahn, fehler: fehler.message, erledigt: true }
        })
        .finally(() => {
          aktiv.delete(seite)
          speichere(run).catch(() => {})
        })
      aktiv.add(seite)
    }
    for (const job of run.manifest.jobs.filter((j) => j.status === 'offen')) {
      if (aktiv.size >= MAX_WORKER) break
      const abhaengig = (job.dependsOn ?? []).map((nr) => run.manifest.jobs.find((j) => j.nr === nr))
      const unaufloesbar = (job.dependsOn ?? []).some((nr) => !run.manifest.jobs.find((j) => j.nr === nr))
      if (unaufloesbar || abhaengig.some((j) => j?.status === 'fehler')) {
        job.status = 'fehler'
        const exit = unaufloesbar ? 97 : 98
        await fehlerSatz(jobVerzeichnis(run, job), job, null, `ABHAENGIGKEIT FEHLER\nexit=${exit}\n`, exit).catch(async (schreibfehler) => {
          await appendFile(LOG, `${new Date().toISOString()} FEHLERSATZ_FEHLER ${job.nr}: ${schreibfehler.message}\n`).catch(() => {})
        })
        await speichere(run)
        continue
      }
      if (abhaengig.some((j) => j?.status !== 'ok')) continue
      const lauf = arbeite(run, job).finally(() => aktiv.delete(lauf))
      aktiv.add(lauf)
    }
    if (aktiv.size) {
      await Promise.race([...aktiv])
      continue
    }
    // Verwaiste 'laufend'-Jobs nach einem Abbruch werden zu Fehlern; ohne
    // Ereignis wuerde die Schleife sonst ohne Warten drehen.
    // WAITING_FOR_EVENT: nur ein tatsaechliches Ereignis (freier Lease) weckt.
    const wartend = run.manifest.jobs.filter((j) => j.status === 'WAITING_FOR_EVENT')
    if (wartend.length && (await freieLeases()) > 0) {
      for (const job of wartend) {
        job.status = 'offen'
        delete job.wartetAuf
      }
      await speichere(run)
      continue
    }
    if (!aktiv.size && wartend.length) {
      // Kein aktiver Job kann die Lease freigeben; Warten ohne Ereignis waere
      // ein Deadlock. Die Jobs enden sichtbar mit exit 97.
      for (const job of wartend) {
        job.status = 'fehler'
        job.exit = 97
        await fehlerSatz(jobVerzeichnis(run, job), job, null, 'KEINE FREIE LEASE\nexit=97\n', 97).catch(() => {})
      }
      await speichere(run)
      continue
    }
    if (!aktiv.size) {
      const verwaist = run.manifest.jobs.filter((j) => j.status === 'laufend')
      if (verwaist.length) {
        for (const job of verwaist) {
          job.status = 'fehler'
          await fehlerSatz(jobVerzeichnis(run, job), job, null, 'VERWAISTER JOB\nexit=97\n', 97).catch(() => {})
        }
        await speichere(run)
        continue
      }
    }
    if (!aktiv.size && !run.manifest.jobs.some((j) => j.status === 'offen' || j.status === 'laufend' || j.status === 'WAITING_FOR_EVENT')) {
      if (await versucheDistill(run)) continue
      break
    }
    if (!aktiv.size && !run.manifest.jobs.some((j) => j.status === 'laufend')) {
      const blockiert = run.manifest.jobs.filter((j) => j.status === 'offen')
      if (blockiert.length) {
        for (const job of blockiert) {
          job.status = 'WAITING_FOR_EVENT'
          job.wartetAuf = 'lease'
          job.seit = new Date().toISOString()
        }
        await speichere(run)
        if (await versucheDistill(run)) continue
        break
      }
    }
  }
  await Promise.allSettled([...aktiv])
}

// Der Distill-Report ist die einzige Quittung. Ohne vollstaendig abgehakte,
// unveraenderte TODO-Liste gibt es kein Last run und keine Archivierung.
async function checkpointPruefen(run) {
  const checkpoint = (run.manifest.checkpoint ??= { phase: 'none', todoHash: null, todos: [], report: null, seit: null, fehlt: [] })
  if (checkpoint.phase === 'geschlossen') return true
  // Auch ein Lauf, der nie ein Modell erreicht hat, sperrt Git bis zur Quittung.
  beginneModelllauf(`checkpoint run ${run.nummer}`)
  const distill = run.manifest.jobs.find((j) => j.rolle === 'distill')
  if (!distill || distill.status !== 'ok') {
    checkpoint.phase = 'offen'
    checkpoint.fehlt = [distill ? `distill status=${distill.status}` : 'distill fehlt']
    await speichere(run)
    return false
  }
  const reportPfad = path.join(jobVerzeichnis(run, distill), 'result.md')
  const text = gibtEs(reportPfad) ? await readFile(reportPfad, 'utf8') : ''
  const todos = leseTodos(text)
  if (!todos.length) {
    // Ohne Checkliste gibt es nichts zu quittieren: das ist ein Fehlversuch,
    // den `--resume` wie einen gescheiterten Distill erneut startet.
    checkpoint.phase = 'offen'
    checkpoint.fehlt = ['TODO-Liste fehlt im Distill-Report']
    distill.status = 'fehler'
    distill.exit = 95
    await speichere(run)
    return false
  }
  // Ohne Bestand wird aufgenommen, auch wenn ein frueherer Versuch ohne
  // Report nur 'offen' gesetzt hat; sonst bliebe der Lauf fuer immer offen.
  if (!checkpoint.todoHash) {
    checkpoint.phase = 'offen'
    checkpoint.todoHash = hashTodos(todos)
    checkpoint.todos = normalisiereTodos(todos).split('\n')
    checkpoint.report = path.relative(ROOT, reportPfad)
    checkpoint.seit = new Date().toISOString()
    await speichere(run)
    return false
  }
  const fehlt = []
  if (hashTodos(todos) !== checkpoint.todoHash) fehlt.push('TODO-Liste weicht vom Bestand ab')
  const offen = todos.filter((eintrag) => !eintrag.erledigt).map((eintrag) => eintrag.id)
  if (offen.length) fehlt.push(`nicht quittiert: ${offen.join(', ')}`)
  checkpoint.fehlt = fehlt
  if (fehlt.length) {
    await speichere(run)
    return false
  }
  checkpoint.phase = 'geschlossen'
  checkpoint.quittiert = new Date().toISOString()
  await speichere(run)
  return true
}

async function finalisiere(run) {
  const terminal = run.manifest.jobs.every((j) => j.status === 'ok' || j.status === 'fehler')
  if (!terminal) return false
  // Reine check-Laeufe ohne Modellarbeit behalten ihren Ablauf.
  if (run.manifest.jobs.some((j) => j.modus === 'llm') && !(await checkpointPruefen(run))) return false
  const fehler = run.manifest.jobs.some((j) => j.status !== 'ok')
  // Nebenbahn-Artefakte bleiben nach der Archivierung nachvollziehbar.
  if (run.manifest.nebenbahn && !run.manifest.nebenbahn.ergebnis) {
    const bericht = path.join(run.pfad, 'nebenbahn', 'ergebnis.json')
    await mkdir(path.dirname(bericht), { recursive: true }).catch(() => {})
    await writeFile(bericht, `${JSON.stringify({ request: run.manifest.request ?? null, ...run.manifest.nebenbahn }, null, 2)}\n`, 'utf8').catch(() => {})
    run.manifest.nebenbahn.ergebnis = 'nebenbahn/ergebnis.json'
  }
  run.manifest.status = fehler || run.manifest.distillFehler ? 'completed_with_errors' : 'success'
  run.manifest.beendet = new Date().toISOString()
  if (run.manifest.commit !== 'done') {
    run.manifest.commit = 'pending'
    await speichere(run)
    const alt = await lastRun()
    if (alt < run.nummer) await setLastRun(run.nummer)
    run.manifest.commit = 'done'
    await speichere(run)
  }
  // Der Request-Lifecycle endet mit dem Lauf; danach gibt es keinen aktiven
  // Request mehr (Hooks arbeiten dann bewusst mit 'unassigned').
  requestLoeschen()
  // Freigabe erst nach Last run: bricht das Setzen ab, bleibt Git gesperrt.
  if (run.manifest.jobs.some((job) => job.modus === 'llm')) gibFrei()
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
  const name = String(roh.name ?? roh.request ?? roh.titel ?? path.basename(datei, '.json'))
  requestSetzen(name, 'pipeline')
  run.manifest.request = name
  const sauber = {
    ...roh,
    jobs: (roh.jobs ?? []).map((j) => ({ ...j, env: Object.fromEntries(Object.keys(j.env ?? {}).map((k) => [k, '***'])) })),
  }
  await writeFile(path.join(run.pfad, 'request.json'), `${JSON.stringify(sauber, null, 2)}\n`, 'utf8')
  await rm(datei, { force: true })
}

// --review: die Review-Queue ausserhalb eines Laufs abarbeiten. Ereignis ist
// der Aufruf nach einer Dateiaenderung; kein Daemon, kein Polling.
async function reviewsAbarbeiten() {
  let anzahl = 0
  for (;;) {
    const anfrage = naechsteReview()
    if (!anfrage) break
    if (dateiHash(anfrage.datei) !== anfrage.hash) {
      queueAbschliessen(anfrage)
      continue
    }
    const lauf = await seitenlauf('review.mjs', [anfrage.pfad])
    anzahl += 1
    console.log(`REVIEW ${anfrage.datei} exit=${lauf.exit}`)
    if (lauf.stdout.trim()) console.log(lauf.stdout.trim())
    if (lauf.stderr.trim()) console.error(lauf.stderr.trim())
    if (lauf.exit === 2 || lauf.exit === 3 || lauf.exit === 4) break
  }
  console.log(anzahl ? `REVIEWS=${anzahl}` : 'REVIEWS=0')
  return 0
}

async function daemon() {
  if (!(await sperre())) {
    console.log('RUNTIME_LAEUFT')
    return 0
  }
  try {
    await mkdir(path.dirname(LOG), { recursive: true })
    // Erste Pruefung des Laufs: nur der Root-Scan der drei Marker, ohne Blockade.
    const stand = leseStatus()
    await appendFile(
      LOG,
      `${new Date().toISOString()} CHECKPOINT STATUS0=${stand.status0 ? 'da' : 'fehlt'} STATUS1=${stand.status1 ? 'da' : 'fehlt'} COMMIT_OK=${stand.commitOk.vorhanden ? (stand.commitOk.leer ? 'leer' : 'ungueltig') : 'fehlt'}\n`,
    ).catch(() => {})
    await raeumeLeases()
    await archiviereAbgeschlossene()
    let offen = await neuesterOffener()
    if (offen?.manifest.commit === 'pending') {
      const geschlossen = !offen.manifest.checkpoint || offen.manifest.checkpoint.phase === 'geschlossen'
      if (!geschlossen) {
        await appendFile(LOG, `${new Date().toISOString()} CHECKPOINT_OFFEN run=${offen.nummer} commit=pending\n`).catch(() => {})
      } else {
        const alt = await lastRun()
        if (alt < offen.nummer) await setLastRun(offen.nummer)
        offen.manifest.commit = 'done'
        offen.abgeschlossen = false
        await speichere(offen)
        offen = null
      }
    }
    if (offen) {
      for (const job of offen.manifest.jobs) {
        if (job.status !== 'laufend') continue
        await beende(job.runId)
        job.status = 'offen'
      }
      // Ein fehlgeschlagener Distill bekommt pro `--resume` genau einen neuen
      // Versuch; ohne gueltigen, quittierten Report bleibt der Lauf offen.
      // Eine Plan-Einreichung (`--daemon`) loest keinen Modellaufruf aus.
      const distill = offen.manifest.jobs.find((job) => job.rolle === 'distill')
      if (fortsetzen && distill && distill.status === 'fehler') {
        distill.status = 'offen'
        distill.exit = null
        distill.runId = null
      }
      offen.manifest.status = 'running'
      await speichere(offen)
    }
    while (true) {
      if (offen) {
        await prozess(offen)
        if (await finalisiere(offen)) {
          await archiviere(offen)
        } else {
          // Offener Checkpoint: kein Last run, keine Archivierung, keine Folgelaeufe.
          await appendFile(
            LOG,
            `${new Date().toISOString()} CHECKPOINT_OFFEN run=${offen.nummer} ${(offen.manifest.checkpoint?.fehlt ?? []).join('; ')}\n`,
          ).catch(() => {})
          return 0
        }
        offen = null
        continue
      }
      const naechste = await naechsteAnfrage()
      if (!naechste) break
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

// Standardzyklus: Vorpruefung, Plan, Umsetzungsvorschlag, zwei parallele Pruefungen.
// Die Destillation haengt die Runtime selbst an; der Plan nennt sie nicht.
function zyklusPlan(aufgabe) {
  const text = String(aufgabe).trim()
  return {
    name: `zyklus-${zufall()}`,
    jobs: [
      { rolle: 'harvest', felder: { auftrag: `Vorpruefung: ${text}. Sammle Regeln, Vertraege, Pflichtdoku und betroffene Dateien mit Pfad:Zeile.` } },
      { rolle: 'reason', dependsOn: ['001'], felder: { frage: `Arbeitspaket fuer: ${text}. Owner, Dateien, Aenderung, Abnahmekriterium, Risiko.` } },
      { rolle: 'editor', dependsOn: ['002'], felder: { auftrag: `Unified Diff fuer: ${text}. Nur Dateien aus Job 002, Begruendung je Hunk.` } },
      { rolle: 'static-analyst', felder: { auftrag: `Pruefe die Umsetzung von: ${text} adversarial am Baum. Pfad:Zeile, Schwere, Korrektur.` } },
      { rolle: 'crosscheck', felder: { auftrag: `Pruefe, ob Doku und Aussagen zu "${text}" gegen den Baum wahr sind. Pfad:Zeile.` } },
    ],
  }
}

async function submit(datei) {
  await mkdir(path.dirname(LOG), { recursive: true })
  const plan = JSON.parse(await readFile(path.resolve(ROOT, datei), 'utf8'))
  return sendePlan(plan)
}

async function sendePlan(plan) {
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
  return 0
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

async function status() {
  const offen = await neuesterOffener()
  if (!offen) {
    const n = await lastRun()
    const inbox = gibtEs(INBOX) ? (await readdir(INBOX)).filter((x) => x.endsWith('.json')).length : 0
    console.log(`KEIN_OFFENER_LAUF LAST_RUN=${n} INBOX=${inbox} DAEMON=${(await brunning()) ? 'laeuft' : 'aus'}`)
    return 0
  }
  const zaehler = (s) => offen.manifest.jobs.filter((j) => j.status === s).length
  console.log(
    `RUN=${offen.nummer} STATUS=${offen.manifest.status} COMMIT=${offen.manifest.commit} CHECKPOINT=${offen.manifest.checkpoint?.phase ?? 'keins'}`,
  )
  console.log(`OFFEN=${zaehler('offen')} LAEUFT=${zaehler('laufend')} OK=${zaehler('ok')} FEHLER=${zaehler('fehler')}`)
  return 0
}

if (nurReview) {
  process.exitCode = await reviewsAbarbeiten()
} else if (nurStatus) {
  process.exitCode = await status()
} else if (submitPfad || planPfad) {
  process.exitCode = await submit(submitPfad || planPfad)
} else if (zyklusAufgabe) {
  process.exitCode = await sendePlan(zyklusPlan(zyklusAufgabe))
} else if (fortsetzen || daemonModus) {
  process.exitCode = await daemon()
} else {
  console.log('BLOCK: --submit <plan>, --plan <plan>, --zyklus "<Aufgabe>", --resume, --daemon, --review oder --status')
  process.exitCode = 2
}
