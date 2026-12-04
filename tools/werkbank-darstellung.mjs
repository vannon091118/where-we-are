// Werkbank-Darstellung: reine Formatierung, kein Dateizugriff ausser den
// Protokoll-Lesern aus werkbank-quelle.mjs.
import { jobLog } from './werkbank-quelle.mjs'

const C = { ok: '\x1b[32m', fehler: '\x1b[31m', laufend: '\x1b[33m', grau: '\x1b[90m', fett: '\x1b[1m', invert: '\x1b[7m', reset: '\x1b[0m' }
// Geometrie kommt vom Aufruf, nicht aus einem Prozess-Global: sonst haengt die
// gerenderte Ausgabe an der Terminalgroesse und ist nicht testbar.
const breite = (vorgabe) => Math.max(60, Math.min(vorgabe?.breite ?? process.stdout.columns ?? 110, 200))
const hoehe = (vorgabe) => Math.max(14, vorgabe?.hoehe ?? process.stdout.rows ?? 34)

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

export function zeilenBauen(z, auswahl, panel, vorgabe) {
  const b = breite(vorgabe)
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
    const platz = Math.max(6, hoehe(vorgabe) - 10)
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
    for (const e of z.ereignisse.slice(0, Math.max(4, hoehe(vorgabe) - 10))) {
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
      const platz = Math.max(4, hoehe(vorgabe) - aus.length - 3)
      for (const zl of zeilen.slice(-platz)) aus.push(zeile(`  ${zl}`))
      if (!log.text.trim()) aus.push(zeile('  (noch kein Protokoll)'))
    }
  }

  aus.push(strich())
  aus.push(zeile('q beenden   r neu zeichnen   1 Jobs   2 Warteschlange   3 Ereignisse   j/k Auswahl'))
  return aus.join('')
}
