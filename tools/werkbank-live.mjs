#!/usr/bin/env node
// Werkbank-Konsole: read-only Live-Ansicht der Agent-Factory im Terminal.
// Ereignisgesteuert ueber fs.watch; kein Polling, kein Timer, keine Schreibzugriffe.
// Aufruf: node tools/werkbank-live.mjs [--run <nr>] [--once] [--json]
import { closeSync, existsSync, openSync, readFileSync, readdirSync, readSync, statSync, watch } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..')
const BASIS = path.join(ROOT, '.agents_factory')
const RES = path.join(BASIS, 'agent_result')
const ARCHIV = path.join(RES, 'jobs')
const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')
const REVIEWS = path.join(BASIS, 'state', 'reviews')
const TRACE = path.join(BASIS, 'state', 'hooks.jsonl')
const argv = process.argv.slice(2)
const wert = (n) => (argv.includes(n) ? argv[argv.indexOf(n) + 1] : null)
const sollRun = wert('--run')
const alsJson = argv.includes('--json')
const einmal = argv.includes('--once') || alsJson

const gibt = (p) => existsSync(p)
const liste = (p) => {
  try {
    return readdirSync(p)
  } catch {
    return []
  }
}
const lies = (p, art = 'text') => {
  try {
    const roh = readFileSync(p, 'utf8')
    return art === 'json' ? JSON.parse(roh) : roh
  } catch {
    return null
  }
}
const pidLebt = (pid) => {
  try {
    process.kill(pid, 0)
    return true
  } catch {
    return false
  }
}
const groesse = (p) => {
  try {
    return statSync(p).size
  } catch {
    return -1
  }
}

// Nur die letzten n Bytes lesen: run.log kann mehrere MB gross sein.
function dateiSchwanz(p, n = 40000) {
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

function manifeste(basis) {
  const treffer = []
  for (const name of liste(basis)) {
    if (!/^\d+$/.test(name)) continue
    const manifest = lies(path.join(basis, name, 'manifest.json'), 'json')
    if (manifest) treffer.push({ nummer: Number(name), pfad: path.join(basis, name), manifest })
  }
  return treffer.sort((a, b) => a.nummer - b.nummer)
}

const letzterRun = () => Number((lies(path.join(ROOT, 'AGENTS.md')) ?? '').match(/^Last run:\s*(\d+)\s*$/m)?.[1] ?? 0)

function marker() {
  const status1 = gibt(path.join(ROOT, 'Status.1'))
  const bytes = groesse(path.join(ROOT, 'COMMIT.OK'))
  return { status0: gibt(path.join(ROOT, 'Status.0')), status1, commitOkBytes: bytes, frei: !status1 && bytes === 0 }
}

function daemon() {
  const daten = lies(path.join(BASIS, 'runtime.lock', 'pid.json'), 'json')
  return { laeuft: Boolean(daten?.pid && pidLebt(daten.pid)), pid: daten?.pid ?? null }
}

function leases() {
  const namen = liste(path.join(BASIS, 'keys')).filter((n) => /^key-\d+\.lock$/.test(n))
  const lebend = namen.filter((n) => pidLebt(lies(path.join(BASIS, 'keys', n), 'json')?.pid)).length
  return { belegt: lebend, dateien: namen.length }
}

// Grenze einmal aus der Runtime lesen statt sie zu raten; fehlt sie, bleibt sie null.
let workerWert
function workerGrenze() {
  if (workerWert !== undefined) return workerWert
  const treffer = (lies(path.join(BASIS, 'ci', 'pipeline.mjs')) ?? '').match(/^const MAX_WORKER\s*=\s*(\d+)\s*$/m)
  workerWert = treffer ? Number(treffer[1]) : null
  return workerWert
}

function reviews() {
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
function laufendeLaeufe() {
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
function lebenderLog(job) {
  if (!job.gestartet) return null
  const ab = new Date(job.gestartet).getTime() - 2000
  const aktiv = laufendeLaeufe().filter(
    (r) => r.rolle === job.rolle && r.modus === job.modus && new Date(r.gestartet ?? 0).getTime() >= ab,
  )
  if (!aktiv.length) return null
  return aktiv.sort((a, b) => new Date(a.gestartet).getTime() - new Date(b.gestartet).getTime())[0].dir
}

function ereignisse(max = 12) {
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

// Zustandsmodell: Rohwerte, keine Anzeigeformatierung. Die Darstellung rechnet.
function zustand() {
  const offen = manifeste(RES)
  const archiv = manifeste(ARCHIV)
  const alle = [...archiv, ...offen]
  const laufend = offen.find((r) => r.manifest.status === 'running' || r.manifest.commit === 'pending')
  const gewaehlt = sollRun ? alle.find((r) => String(r.nummer) === String(sollRun)) ?? null : laufend ?? alle.slice(-1)[0] ?? null
  return {
    zeit: new Date().toISOString(),
    lastRun: letzterRun(),
    worker: workerGrenze(),
    marker: marker(),
    daemon: daemon(),
    leases: leases(),
    inbox: liste(path.join(BASIS, 'inbox')).filter((n) => n.endsWith('.json')).length,
    reviews: reviews(),
    ereignisse: ereignisse(),
    laufend: Boolean(laufend),
    run: gewaehlt
      ? {
          nummer: gewaehlt.nummer,
          name: gewaehlt.manifest.name ?? null,
          status: gewaehlt.manifest.status ?? null,
          commit: gewaehlt.manifest.commit ?? null,
          checkpoint: gewaehlt.manifest.checkpoint?.phase ?? null,
          checkpointFehlt: gewaehlt.manifest.checkpoint?.fehlt ?? [],
          gestartet: gewaehlt.manifest.gestartet ?? null,
          beendet: gewaehlt.manifest.beendet ?? null,
          pfad: path.relative(ROOT, gewaehlt.pfad).split(path.sep).join('/'),
          nebenbahn: gewaehlt.manifest.nebenbahn ?? null,
          jobs: (gewaehlt.manifest.jobs ?? []).map((j) => ({
            nr: j.nr,
            rolle: j.rolle,
            modus: j.modus,
            status: j.status,
            exit: j.exit ?? null,
            runId: j.runId ?? null,
            key: j.key ?? null,
            flach: Boolean(j.flach),
            contract: j.contract ? { ok: Boolean(j.contract.ok), status: j.contract.status ?? null, versuche: j.contract.versuche ?? null } : null,
            handoffs: (j.handoffs ?? []).length,
            handoffFehler: (j.handoffFehler ?? []).length,
            gestartet: j.gestartet ?? null,
            beendet: j.beendet ?? null,
          })),
        }
      : null,
    archiv: archiv.map((r) => ({ nummer: r.nummer, name: r.manifest.name ?? null, status: r.manifest.status ?? null })),
  }
}

function jobVerzeichnis(run, job) {
  return job.flach ? run.pfad : path.join(run.pfad, 'jobs', job.nr)
}

// Ein Jobprotokoll: run.log des Modellaufs, sonst der kanonische Satz im Run.
function jobLog(run, job) {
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

// ---------- Darstellung ----------
const C = { ok: '\x1b[32m', fehler: '\x1b[31m', laufend: '\x1b[33m', grau: '\x1b[90m', fett: '\x1b[1m', invert: '\x1b[7m', reset: '\x1b[0m' }
const breite = () => Math.max(60, Math.min(process.stdout.columns || 110, 200))
const hoehe = () => Math.max(14, process.stdout.rows || 34)

// Kuerzen darf keine Farbsequenz offen lassen: Reset immer am Zeilenende.
function kuerzen(s, n) {
  const roh = String(s ?? '').replace(/\r/g, '').replace(/\t/g, '  ')
  const text = roh.length <= n ? roh : `${roh.slice(0, Math.max(0, n - 1))}…`
  return roh.includes('\x1b') && !text.endsWith(C.reset) ? `${text}${C.reset}` : text
}
// \x1b[K je Zeile: ein kuerzerer Frame darf keinen alten Zeilenschwanz stehen lassen.
const zeile = (s) => `${kuerzen(s, breite() - 1)}\x1b[K\n`
const strich = () => `${C.grau}${'-'.repeat(Math.max(10, breite() - 1))}${C.reset}\n`
const marke = (status) => (status === 'ok' ? `${C.ok}+${C.reset}` : status === 'fehler' ? `${C.fehler}!${C.reset}` : status === 'laufend' ? `${C.laufend}~${C.reset}` : ' ')

function dauer(start, ende) {
  const a = new Date(start ?? 0).getTime()
  const b = ende ? new Date(ende).getTime() : Date.now()
  if (!a || !Number.isFinite(b) || b < a) return '-'
  const s = Math.round((b - a) / 1000)
  if (s < 60) return `${s}s`
  const m = Math.floor(s / 60)
  return m < 60 ? `${m}m${String(s % 60).padStart(2, '0')}s` : `${Math.floor(m / 60)}h${String(m % 60).padStart(2, '0')}m`
}

const contractText = (c) => (c ? `${c.versuche ?? '?'}x ${c.ok ? 'ok' : c.status ?? 'nein'}` : '-')

function zeilenBauen(z, auswahl, panel) {
  const b = breite()
  const aus = []
  aus.push(`${C.invert}${kuerzen(` WERKBANK  ${new Date(z.zeit).toLocaleString('de-DE')} `, b - 1)}${C.reset}\n`)
  const r = z.run
  const kopf = r
    ? `RUN ${r.nummer}  ${kuerzen(r.name ?? '', 26)}  status=${r.status}  commit=${r.commit}  checkpoint=${r.checkpoint ?? 'keins'}`
    : 'KEIN LAUF'
  aus.push(zeile(`${C.fett}${kopf}${C.reset}`))
  aus.push(
    zeile(
      `LAST_RUN=${z.lastRun}   Status.0=${z.marker.status0 ? 'da' : 'fehlt'} Status.1=${z.marker.status1 ? 'da' : 'fehlt'}` +
        ` COMMIT.OK=${z.marker.commitOkBytes < 0 ? 'fehlt' : z.marker.commitOkBytes === 0 ? 'leer' : 'nicht leer'}` +
        `${z.marker.frei ? ' FREI' : ' GESPERRT'}   DAEMON=${z.daemon.laeuft ? `laeuft/${z.daemon.pid}` : 'aus'}`,
    ),
  )
  aus.push(
    zeile(
      `INBOX=${z.inbox}   WORKER=${z.worker ?? '?'}   LEASES=${z.leases.belegt}${z.leases.dateien ? `/${z.leases.dateien}` : ''}` +
        `   REVIEWS queue=${z.reviews.queue.length} blocker=${z.reviews.blocker.length}${z.reviews.queue.length ? '  <-- Warteschlange' : ''}` +
        `${r?.nebenbahn?.art ? `   SLOT_B=${r.nebenbahn.art}${r.nebenbahn.erledigt ? ' fertig' : ' laeuft'}` : ''}`,
    ),
  )
  if (r?.checkpointFehlt?.length) aus.push(zeile(`${C.fehler}CHECKPOINT: ${r.checkpointFehlt.join('; ')}${C.reset}`))
  aus.push(strich())

  if (panel === 2) {
    const platz = Math.max(6, hoehe() - 10)
    aus.push(zeile(`${C.fett}WARTESCHLANGE${C.reset}  ${z.reviews.queue.length} Review(s), ${z.reviews.blocker.length} offene Blocker`))
    aus.push(zeile('  datei                                                            request       versuche'))
    const queuePlatz = Math.max(3, Math.ceil(platz / 2))
    for (const q of z.reviews.queue.slice(0, queuePlatz)) {
      aus.push(zeile(`  ${kuerzen(q.datei, 62).padEnd(62)} ${kuerzen(q.request, 12).padEnd(12)} ${q.versuche}`))
    }
    if (!z.reviews.queue.length) aus.push(zeile('  (leer)'))
    aus.push(zeile(''))
    aus.push(zeile(`${C.fett}OFFENE BLOCKER${C.reset}`))
    for (const bl of z.reviews.blocker.slice(0, Math.max(2, platz - queuePlatz - 3))) {
      aus.push(zeile(`  ${kuerzen(bl.datei, 44).padEnd(44)} ${kuerzen(bl.findings[0] ?? '', b - 50)}`))
    }
    if (!z.reviews.blocker.length) aus.push(zeile('  (keine)'))
  } else if (panel === 3) {
    aus.push(zeile(`${C.fett}EREIGNISSE${C.reset}  Sperren und Hook-Reviews`))
    for (const e of z.ereignisse.slice(0, Math.max(4, hoehe() - 10))) {
      aus.push(zeile(`  ${e.zeit.slice(11, 19)}  ${e.ereignis.padEnd(14)} ${kuerzen(e.datei, b - 32)}`))
    }
    if (!z.ereignisse.length) aus.push(zeile('  (keine)'))
  } else if (!r) {
    aus.push(zeile('Kein offener Lauf. Start: node .agents_factory/ci/pipeline.mjs --zyklus "<Aufgabe>"'))
    for (const a of z.archiv.slice(-5)) aus.push(zeile(`  Run ${String(a.nummer).padEnd(3)} ${String(a.status).padEnd(22)} ${a.name ?? ''}`))
    aus.push(zeile('Archiv ansehen: --run <nr>'))
  } else {
    aus.push(zeile(`${C.fett}JOBS (${r.jobs.length})${C.reset}  ${r.pfad}`))
    aus.push(zeile('  nr  rolle             modus  status              exit  dauer   key  contract'))
    r.jobs.forEach((j, i) => {
      aus.push(
        zeile(
          `${i === auswahl ? '>' : ' '}${marke(j.status)} ${j.nr.padEnd(3)} ${kuerzen(j.rolle, 16).padEnd(16)} ${String(j.modus).padEnd(6)} ` +
            `${String(j.status).padEnd(19)} ${String(j.exit ?? '-').padEnd(5)} ${dauer(j.gestartet, j.beendet).padEnd(7)} ${String(j.key ?? '-').padEnd(4)} ` +
            `${contractText(j.contract)}${j.handoffs ? `  ->${j.handoffs}` : ''}${j.handoffFehler ? `  !!${j.handoffFehler}` : ''}`,
        ),
      )
    })
    if (!r.jobs.length) aus.push(zeile('  (keine Jobs)'))
    aus.push(strich())
    const job = r.jobs[auswahl]
    if (job) {
      const log = jobLog(r, job)
      aus.push(zeile(`${C.fett}LOG ${job.nr} ${job.rolle}${C.reset}  ${log.pfad}`))
      const zeilen = log.text.trimEnd().split(/\r?\n/)
      const platz = Math.max(4, hoehe() - aus.length - 3)
      for (const zl of zeilen.slice(-platz)) aus.push(zeile(`  ${zl}`))
      if (!log.text.trim()) aus.push(zeile('  (noch kein Protokoll)'))
    }
  }

  aus.push(strich())
  aus.push(zeile('q beenden   r neu zeichnen   1 Jobs   2 Warteschlange   3 Ereignisse   j/k Auswahl'))
  return aus.join('')
}

// ---------- Ereignisbindung ----------
let beobachter = []
const beobachtet = new Set()
let signatur = ''
let interactive = false
let auswahl = 0
let panel = 1

function zieleFuer(z) {
  const ziele = [RES, ARCHIV, RUNS, path.join(BASIS, 'inbox'), path.join(BASIS, 'keys'), path.join(BASIS, 'runtime.lock'), path.join(REVIEWS, 'queue'), path.join(REVIEWS, 'blockers')]
  if (z.run) {
    ziele.push(path.join(RES, String(z.run.nummer)))
    for (const j of z.run.jobs) ziele.push(jobVerzeichnis(z.run, j))
    for (const j of z.run.jobs) if (j.runId) ziele.push(path.join(RUNS, j.runId))
  }
  for (const r of laufendeLaeufe()) ziele.push(r.dir)
  if (panel === 3) ziele.push(TRACE)
  return [...new Set(ziele)]
}

// Nur neu binden, wenn sich Ziele geaendert haben: kein Abbau im eigenen Callback.
function bewache(z) {
  const ziele = zieleFuer(z)
  const neu = `${panel}|${ziele.join('|')}`
  if (neu !== signatur) {
    signatur = neu
    for (const w of beobachter) {
      try {
        w.close()
      } catch {
        // Schon zu.
      }
    }
    beobachter = []
    beobachtet.clear()
  }
  // Fehlgeschlagene Pfade werden bei jedem Redraw erneut versucht: ein
  // Jobordner entsteht erst nach dem Start und aendert die Signatur nicht.
  for (const ziel of ziele) {
    if (beobachtet.has(ziel)) continue
    try {
      beobachter.push(watch(ziel, anstoss))
      beobachtet.add(ziel)
    } catch {
      // Pfad existiert noch nicht.
    }
  }
}

let geplant = false
function anstoss() {
  if (!interactive || geplant) return
  geplant = true
  queueMicrotask(async () => {
    geplant = false
    await neu()
  })
}

async function neu() {
  const z = zustand()
  if (z.run && auswahl >= z.run.jobs.length) auswahl = Math.max(0, z.run.jobs.length - 1)
  bewache(z)
  process.stdout.write(`\x1b[H${zeilenBauen(z, auswahl, panel)}\x1b[J`)
}

const start = zustand()
if (alsJson) {
  process.stdout.write(`${JSON.stringify(start, null, 2)}\n`)
} else if (einmal || !process.stdout.isTTY) {
  auswahl = Math.max(0, (start.run?.jobs.length ?? 1) - 1)
  process.stdout.write(zeilenBauen(start, auswahl, 1))
  process.stdout.write('\n')
} else {
  interactive = true
  process.stdout.write('\x1b[?1049h\x1b[?25l')
  const beenden = () => {
    process.stdout.write('\x1b[?25h\x1b[?1049l')
    for (const w of beobachter) {
      try {
        w.close()
      } catch {
        // Egal.
      }
    }
    process.exit(0)
  }
  process.on('SIGINT', beenden)
  process.on('SIGTERM', beenden)
  process.stdout.on('resize', () => {
    // Nach dem Resize erst im naechsten Tick zeichnen, sonst gilt noch die alte Breite.
    setImmediate(() => {
      process.stdout.write('\x1b[2J')
      void neu()
    })
  })
  process.stdin.setRawMode?.(true)
  process.stdin.resume()
  process.stdin.setEncoding('utf8')
  process.stdin.on('data', async (taste) => {
    if (taste === 'q' || taste === '\u0003') beenden()
    else if (taste === '1') panel = 1
    else if (taste === '2') panel = 2
    else if (taste === '3') panel = 3
    else if (taste === 'j') auswahl += 1
    else if (taste === 'k') auswahl = Math.max(0, auswahl - 1)
    await neu()
  })
  auswahl = Math.max(0, (start.run?.jobs.length ?? 1) - 1)
  await neu()
}
