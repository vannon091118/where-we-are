// Werkbank-Quelle: die einzigen Dateizugriffe der Konsole, ausschliesslich lesend.
// Dieses Modul importiert nichts Lokales; zustand und darstellung haengen daran.
import { closeSync, existsSync, openSync, readFileSync, readdirSync, readSync, statSync } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

export const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..')
export const BASIS = path.join(ROOT, '.agents_factory')
export const RES = path.join(BASIS, 'agent_result')
export const ARCHIV = path.join(RES, 'jobs')
export const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')
export const REVIEWS = path.join(BASIS, 'state', 'reviews')
export const TRACE = path.join(BASIS, 'state', 'hooks.jsonl')

export const gibt = (p) => existsSync(p)
export const liste = (p) => {
  try {
    return readdirSync(p)
  } catch {
    return []
  }
}
export const lies = (p, art = 'text') => {
  try {
    const roh = readFileSync(p, 'utf8')
    return art === 'json' ? JSON.parse(roh) : roh
  } catch {
    return null
  }
}
export const pidLebt = (pid) => {
  try {
    process.kill(pid, 0)
    return true
  } catch {
    return false
  }
}
export const groesse = (p) => {
  try {
    return statSync(p).size
  } catch {
    return -1
  }
}

// Nur die letzten n Bytes lesen: run.log kann mehrere MB gross sein.
export function dateiSchwanz(p, n = 40000) {
  try {
    const fd = openSync(p, 'r')
    const gesamt = statSync(p).size
    const start = Math.max(0, gesamt - n)
    const puffer = Buffer.alloc(gesamt - start)
    readSync(fd, puffer, 0, puffer.length, start)
    closeSync(fd)
    return puffer.toString('utf8')
  } catch {
    return ''
  }
}

export function manifeste(basis) {
  const treffer = []
  for (const name of liste(basis)) {
    if (!/^\d+$/.test(name)) continue
    const manifest = lies(path.join(basis, name, 'manifest.json'), 'json')
    if (manifest) treffer.push({ nummer: Number(name), pfad: path.join(basis, name), manifest })
  }
  return treffer.sort((a, b) => a.nummer - b.nummer)
}

export const letzterRun = () => Number((lies(path.join(ROOT, 'AGENTS.md')) ?? '').match(/^Last run:\s*(\d+)\s*$/m)?.[1] ?? 0)

export function marker() {
  const status1 = gibt(path.join(ROOT, 'Status.1'))
  const bytes = groesse(path.join(ROOT, 'COMMIT.OK'))
  return { status0: gibt(path.join(ROOT, 'Status.0')), status1, commitOkBytes: bytes, frei: !status1 && bytes === 0 }
}

export function daemon() {
  const daten = lies(path.join(BASIS, 'runtime.lock', 'pid.json'), 'json')
  return { laeuft: Boolean(daten?.pid && pidLebt(daten.pid)), pid: daten?.pid ?? null }
}

export function leases() {
  const namen = liste(path.join(BASIS, 'keys')).filter((n) => /^key-\d+\.lock$/.test(n))
  const lebend = namen.filter((n) => pidLebt(lies(path.join(BASIS, 'keys', n), 'json')?.pid)).length
  return { belegt: lebend, dateien: namen.length }
}

// Grenze einmal aus der Runtime lesen statt sie zu raten; fehlt sie, bleibt sie null.
let workerWert
export function workerGrenze() {
  if (workerWert !== undefined) return workerWert
  const treffer = (lies(path.join(BASIS, 'ci', 'pipeline.mjs')) ?? '').match(/^const MAX_WORKER\s*=\s*(\d+)\s*$/m)
  workerWert = treffer ? Number(treffer[1]) : null
  return workerWert
}

export function reviews() {
  const queue = liste(path.join(REVIEWS, 'queue'))
    .filter((n) => n.endsWith('.json'))
    .map((n) => lies(path.join(REVIEWS, 'queue', n), 'json'))
    .filter(Boolean)
    .map((q) => ({ datei: q.datei, request: q.request, versuche: q.versuche ?? 0, seit: q.angefordert ?? '' }))
    .sort((a, b) => String(a.seit).localeCompare(String(b.seit)))
  const blocker = liste(path.join(REVIEWS, 'blockers'))
    .map((n) => lies(path.join(REVIEWS, 'blockers', n), 'json'))
    .filter((b) => b && b.status === 'offen')
    .map((b) => ({
      datei: b.datei,
      findings: (b.findings ?? []).map((f) => (typeof f === 'string' ? f : f.problem ?? '')).filter(Boolean),
    }))
  return { queue, blocker }
}

// Waehrend ein Job laeuft, steht sein Protokoll nur im Artefaktlauf; der
// kanonische Satz im Run entsteht erst am Ende. Deshalb den lebenden Lauf
// ueber PID und Rolle finden, nicht ueber job.runId (die kommt erst beim Exit).
export function laufendeLaeufe() {
  const ids = liste(RUNS).filter((n) => /^\d{4}-/.test(n)).sort().reverse().slice(0, 8)
  const treffer = []
  for (const id of ids) {
    const dir = path.join(RUNS, id)
    const pid = lies(path.join(dir, 'pid.json'), 'json')?.pid
    if (!pid || !pidLebt(pid)) continue
    const meta = lies(path.join(dir, 'meta.json'), 'json')
    treffer.push({ id, dir, rolle: meta?.rolle ?? null, modus: meta?.modus ?? null, gestartet: meta?.gestartet ?? null })
  }
  return treffer
}

// Nur ein Lauf, der nach dem Job startete und denselben Modus hat, darf dessen
// Protokoll liefern; ein plausibles falsches Log waere schlimmer als keins.
export function lebenderLog(job) {
  if (!job.gestartet) return null
  const ab = new Date(job.gestartet).getTime() - 2000
  const aktiv = laufendeLaeufe().filter(
    (r) => r.rolle === job.rolle && r.modus === job.modus && new Date(r.gestartet ?? 0).getTime() >= ab,
  )
  if (!aktiv.length) return null
  return aktiv.sort((a, b) => new Date(a.gestartet).getTime() - new Date(b.gestartet).getTime())[0].dir
}

export function ereignisse(max = 12) {
  const interessant = new Set(['review-cli', 'review-sperre', 'git-sperre', 'runtime-schutz', 'blocker-sperre'])
  const treffer = []
  for (const zeile of (lies(TRACE) ?? '').trim().split(/\r?\n/).slice(-400)) {
    try {
      const e = JSON.parse(zeile)
      if (!interessant.has(e.ereignis)) continue
      treffer.push({ zeit: e.zeit, ereignis: e.ereignis, datei: e.datei ?? e.art ?? '', blockiert: e.blockiert === true })
    } catch {
      // Unlesbare Spurzeile ignorieren.
    }
  }
  return treffer.slice(-max)
}

export function jobVerzeichnis(run, job) {
  return job.flach ? run.pfad : path.join(run.pfad, 'jobs', job.nr)
}

// Ein Jobprotokoll: run.log des Modellaufs, sonst der kanonische Satz im Run.
export function jobLog(run, job) {
  const verzeichnis = jobVerzeichnis(run, job)
  const kandidaten = []
  if (job.runId) kandidaten.push(path.join(RUNS, job.runId, 'run.log'))
  const lebend = job.status === 'laufend' ? lebenderLog(job) : null
  if (lebend) kandidaten.push(path.join(lebend, 'run.log'))
  kandidaten.push(path.join(verzeichnis, 'run.log'), path.join(verzeichnis, 'result.md'))
  for (const kandidat of kandidaten) {
    const text = dateiSchwanz(kandidat)
    if (text.trim()) return { pfad: path.relative(ROOT, kandidat).split(path.sep).join('/'), text }
  }
  return { pfad: '(kein Protokoll)', text: '' }
}
