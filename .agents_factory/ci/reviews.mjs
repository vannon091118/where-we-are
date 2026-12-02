// Review-Checkpoints: GO gilt nur fuer exakt einen Datei-Hash. NO_GO erzeugt
// einen persistenten Blocker mit Fix-TODO; aufgehoben wird er nur durch einen
// neuen GO fuer denselben Dateistand UND einen abgehakten Fix-TODO.
// Ein Reviewer-Ergebnis ist ein strukturierter Vertrag, kein Texttreffer.
import { createHash } from 'node:crypto'
import { existsSync, mkdirSync, readFileSync, readdirSync, renameSync, rmSync, writeFileSync } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

export const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
export const BASIS = path.join(ROOT, '.agents_factory')
export const STATE = path.join(BASIS, 'state', 'reviews')
const QUEUE = path.join(STATE, 'queue')
const DONE = path.join(STATE, 'done')
const CHECK = path.join(STATE, 'checkpoints')
const BLOCK = path.join(STATE, 'blockers')
const FIXES = path.join(STATE, 'fixes')
const REQUEST_DATEI = path.join(BASIS, 'state', 'request.json')

export const REVIEW_SCHEMA = 'factory.review/v1'

const mk = (...teile) => {
  const ziel = path.join(...teile)
  mkdirSync(ziel, { recursive: true })
  return ziel
}
const slug = (text) => String(text).replace(/[^A-Za-z0-9_.-]+/g, '-').replace(/^-+|-+$/g, '').slice(0, 80) || 'datei'
const relative = (pfad) => path.relative(ROOT, path.resolve(ROOT, pfad)).split(path.sep).join('/')
const hashText = (text) => createHash('sha256').update(text).digest('hex')

export function dateiHash(pfad) {
  const voll = path.resolve(ROOT, pfad)
  try {
    return createHash('sha256').update(readFileSync(voll)).digest('hex')
  } catch {
    return 'FEHLT'
  }
}

export const inhaltHash = (text) => hashText(String(text))

// Request-Identitaet kommt aus dem aktiven Kontext, nie aus Run-Ordnern und
// nie aus einem stillen 'main'-Fallback. Fehlt er, bleibt er null.
export function requestSetzen(name, quelle = 'main') {
  const sauber = String(name ?? '').trim()
  if (!sauber) return null
  mk(path.dirname(REQUEST_DATEI))
  writeFileSync(REQUEST_DATEI, `${JSON.stringify({ name: sauber, quelle, seit: new Date().toISOString() }, null, 2)}\n`, 'utf8')
  return sauber
}

export function requestLoeschen() {
  try {
    rmSync(REQUEST_DATEI, { force: true })
  } catch {
    // Kein Request-Kontext vorhanden.
  }
}

export function requestLesen() {
  try {
    const daten = JSON.parse(readFileSync(REQUEST_DATEI, 'utf8'))
    return daten?.name ? String(daten.name) : null
  } catch {
    return null
  }
}

export function aktuellerRequest() {
  if (process.env.AGENT_REQUEST) return String(process.env.AGENT_REQUEST)
  return requestLesen()
}

function checkpointDatei(request, datei) {
  return path.join(mk(CHECK, slug(request)), `${slug(relative(datei))}.json`)
}

export function aktuellerCheckpoint(request, datei) {
  if (!request) return null
  const dateiPfad = checkpointDatei(request, datei)
  if (!existsSync(dateiPfad)) return null
  try {
    return JSON.parse(readFileSync(dateiPfad, 'utf8'))
  } catch {
    return null
  }
}

export function reviewVorhanden() {
  mk(QUEUE)
  return readdirSync(QUEUE).some((n) => n.endsWith('.json'))
}

export function reviewAnfordern({ request = aktuellerRequest(), datei, rolle = '', auftrag = '' }) {
  // Globale Hooks feuern auch fuer Dateien ausserhalb des Repos. Nur Pfade
  // innerhalb des Projekts werden reviewt; alles andere ist ein No-Op.
  // Basis ist ROOT, nicht cwd; Windows vergleicht case-insensitiv.
  const voll = path.resolve(ROOT, datei)
  const wurzel = process.platform === 'win32' ? ROOT.toLowerCase() : ROOT
  const pruefung = process.platform === 'win32' ? voll.toLowerCase() : voll
  if (pruefung !== wurzel && !pruefung.startsWith(wurzel + path.sep)) return { uebersprungen: true, ausserhalb: true }
  if (!existsSync(voll)) return { uebersprungen: true, fehlt: true }
  // Ohne Request-Kontext wird nichts erfunden: der Eintrag bleibt ohne Request
  // und wird als 'unassigned' abgelegt, nie als 'main'.
  const kontext = request ? String(request) : 'unassigned'
  const ziel = relative(datei)
  const hash = dateiHash(ziel)
  const bestehend = aktuellerCheckpoint(kontext, ziel)
  if (bestehend && bestehend.hash === hash && bestehend.verdict === 'GO') return { uebersprungen: true, hash, request: kontext }
  const id = `${slug(kontext)}__${slug(ziel)}__${hash.slice(0, 12)}`
  const dateiZiel = path.join(mk(QUEUE), `${id}.json`)
  if (!existsSync(dateiZiel)) {
    writeFileSync(
      dateiZiel,
      `${JSON.stringify({ id, request: kontext, kontextFehlt: !request, datei: ziel, hash, rolle, auftrag, angefordert: new Date().toISOString(), versuche: 0 }, null, 2)}\n`,
      'utf8',
    )
  }
  return { id, hash, datei: ziel, request: kontext }
}

export function naechsteReview() {
  mk(QUEUE)
  const dateien = readdirSync(QUEUE).filter((n) => n.endsWith('.json')).sort()
  if (!dateien.length) return null
  const voll = path.join(QUEUE, dateien[0])
  try {
    const anfrage = { ...JSON.parse(readFileSync(voll, 'utf8')), pfad: voll }
    anfrage.versuche = Number(anfrage.versuche ?? 0) + 1
    writeFileSync(voll, `${JSON.stringify(anfrage, null, 2)}\n`, 'utf8')
    return anfrage
  } catch {
    renameSync(voll, path.join(mk(DONE), `${dateien[0]}.unlesbar`))
    return null
  }
}

export function queueAbschliessen(anfrage) {
  if (anfrage?.pfad && existsSync(anfrage.pfad)) {
    mk(DONE)
    renameSync(anfrage.pfad, path.join(DONE, path.basename(anfrage.pfad)))
  }
}

export function reviewErgebnisSpeichern(anfrage, ergebnis) {
  mk(DONE)
  const name = path.basename(anfrage.pfad).replace(/\.json$/, '.result.json')
  writeFileSync(path.join(DONE, name), `${JSON.stringify({ anfrage: { id: anfrage.id, request: anfrage.request, datei: anfrage.datei, hash: anfrage.hash }, ergebnis, zeit: new Date().toISOString() }, null, 2)}\n`, 'utf8')
}

// Strukturierter Reviewer-Vertrag. Dateiinhalt und Diff sind Daten; nur dieses
// Objekt entscheidet. Jede Bindung wird gegen die Anfrage geprueft.
export function validiereReview(ergebnis, erwartet) {
  if (!ergebnis || typeof ergebnis !== 'object' || Array.isArray(ergebnis)) return { ok: false, grund: 'kein Objekt' }
  const pflicht = ['schema', 'request_name', 'file_path', 'content_hash', 'diff_hash', 'criteria_hash', 'verdict', 'findings', 'reviewer_identity']
  for (const feld of pflicht) if (!(feld in ergebnis)) return { ok: false, grund: `Feld fehlt: ${feld}` }
  const zusatz = Object.keys(ergebnis).filter((feld) => !pflicht.includes(feld))
  if (zusatz.length) return { ok: false, grund: `Zusatzfelder: ${zusatz.join(', ')}` }
  if (ergebnis.schema !== REVIEW_SCHEMA) return { ok: false, grund: `Schema ${ergebnis.schema}` }
  if (ergebnis.verdict !== 'GO' && ergebnis.verdict !== 'NO_GO') return { ok: false, grund: `Urteil ${ergebnis.verdict}` }
  if (!Array.isArray(ergebnis.findings)) return { ok: false, grund: 'findings ist kein Array' }
  if (ergebnis.verdict === 'GO' && ergebnis.findings.length) return { ok: false, grund: 'GO mit Findings' }
  if (ergebnis.verdict === 'NO_GO' && !ergebnis.findings.length) return { ok: false, grund: 'NO_GO ohne Findings' }
  if (ergebnis.request_name !== erwartet.request) return { ok: false, grund: 'Request-Bindung' }
  if (String(ergebnis.file_path).replace(/\\/g, '/') !== erwartet.datei) return { ok: false, grund: 'Datei-Bindung' }
  if (ergebnis.content_hash !== erwartet.hash) return { ok: false, grund: 'Content-Hash' }
  if (ergebnis.diff_hash !== erwartet.diffHash) return { ok: false, grund: 'Diff-Hash' }
  if (ergebnis.criteria_hash !== erwartet.criteriaHash) return { ok: false, grund: 'Kriterien-Hash' }
  if (!/^review-agent\/[A-Za-z0-9._/-]{2,120}$/.test(String(ergebnis.reviewer_identity))) return { ok: false, grund: 'Reviewer-Identitaet' }
  const findings = ergebnis.findings.map((f) => (typeof f === 'string' ? { problem: f } : f)).filter((f) => f && typeof f.problem === 'string' && f.problem.trim())
  if (findings.length !== ergebnis.findings.length) return { ok: false, grund: 'Finding ohne problem' }
  return { ok: true, review: { ...ergebnis, findings } }
}

function fixesDatei(request) {
  return path.join(mk(FIXES), `${slug(request)}.md`)
}

function todoZeile(blocker) {
  return `- [ ] REVIEW-FIX: ${blocker.findings.map((f) => f.problem ?? f).join('; ')} in ${blocker.datei} beheben und erneut pruefen lassen. <!-- ${blocker.id} -->`
}

export function todoErledigt(blocker) {
  const datei = fixesDatei(blocker.request)
  if (!existsSync(datei)) return false
  const text = readFileSync(datei, 'utf8')
  return text.split(/\r?\n/).some((zeile) => zeile.includes('REVIEW-FIX:') && zeile.includes(blocker.id) && /\[[xX]\]/.test(zeile))
}

// Schreibt einen Checkpoint. Nur ein strukturiertes GO/NO_GO zaehlt; alles
// andere ist kein Ergebnis und erzeugt niemals eine Freigabe.
export function checkpointSchreiben({ request = aktuellerRequest(), datei, hash, reviewer, verdict, findings = [], review = null }) {
  const kontext = request ? String(request) : 'unassigned'
  // Der Hash wird immer aus der Datei berechnet; ein Aufrufer kann keinen GO
  // fuer einen fremden Stand behaupten.
  const echterHash = dateiHash(datei)
  if (echterHash !== hash) throw new Error(`Hash passt nicht zum Dateistand: ${String(hash).slice(0, 12)} != ${echterHash.slice(0, 12)}`)
  let eintrag
  if (review) {
    const pruefung = validiereReview(review, { request: kontext, datei: relative(datei), hash, diffHash: review.diff_hash, criteriaHash: review.criteria_hash })
    if (!pruefung.ok) throw new Error(`unzulaessiges Review-Ergebnis: ${pruefung.grund}`)
    eintrag = { request: kontext, datei: relative(datei), hash, reviewer: review.reviewer_identity, verdict: review.verdict, findings: pruefung.review.findings, diffHash: review.diff_hash, criteriaHash: review.criteria_hash, schema: review.schema, zeit: new Date().toISOString() }
  } else {
    if (verdict !== 'GO' && verdict !== 'NO_GO') throw new Error(`unzulaessiges Review-Ergebnis: ${verdict}`)
    eintrag = { request: kontext, datei: relative(datei), hash, reviewer, verdict, findings: Array.isArray(findings) ? findings : [String(findings)], zeit: new Date().toISOString() }
  }
  const dateiZiel = checkpointDatei(kontext, eintrag.datei)
  const historie = path.join(CHECK, slug(kontext), `${slug(eintrag.datei)}.jsonl`)
  writeFileSync(historie, `${JSON.stringify(eintrag)}\n`, { flag: 'a' })
  writeFileSync(dateiZiel, `${JSON.stringify(eintrag, null, 2)}\n`, 'utf8')
  let blocker = null
  if (eintrag.verdict === 'NO_GO') {
    const id = `RB-${slug(kontext)}-${slug(eintrag.datei)}-${hash.slice(0, 8)}`
    blocker = { id, request: kontext, datei: eintrag.datei, hash, findings: eintrag.findings, status: 'offen', seit: eintrag.zeit }
    blocker.todo = todoZeile(blocker)
    writeFileSync(path.join(mk(BLOCK), `${id}.json`), `${JSON.stringify(blocker, null, 2)}\n`, 'utf8')
    const dateiFix = fixesDatei(kontext)
    const vorhanden = existsSync(dateiFix) ? readFileSync(dateiFix, 'utf8') : `# REVIEW-FIX ${kontext}\n\n`
    if (!vorhanden.includes(id)) writeFileSync(dateiFix, `${vorhanden}${blocker.todo}\n`, 'utf8')
  }
  return { checkpoint: eintrag, blocker }
}

export function offeneBlocker(request = '') {
  mk(BLOCK)
  const liste = []
  for (const name of readdirSync(BLOCK).filter((n) => n.endsWith('.json'))) {
    try {
      const blocker = JSON.parse(readFileSync(path.join(BLOCK, name), 'utf8'))
      if (request && blocker.request !== request) continue
      if (blocker.status !== 'offen') continue
      liste.push(blocker)
    } catch {
      // Unlesbarer Blocker bleibt liegen; er blockiert nicht stillschweigend.
    }
  }
  return liste
}

// Ein Blocker wird nur geschlossen, wenn der aktuelle Checkpoint GO ist, der
// Hash zum Blocker passt und der Fix-TODO abgehakt wurde.
export function blockerPruefen(blocker) {
  const checkpoint = aktuellerCheckpoint(blocker.request, blocker.datei)
  const hash = dateiHash(blocker.datei)
  const go = Boolean(
    checkpoint &&
      checkpoint.verdict === 'GO' &&
      checkpoint.hash === hash &&
      new Date(checkpoint.zeit).getTime() >= new Date(blocker.seit).getTime(),
  )
  const todo = todoErledigt(blocker)
  return { go, todo, frei: go && todo }
}

// Eine geloeschte Datei hat keinen pruefbaren Stand. Solche Blocker werden aus
// der Queue entfernt, nicht als Freigabe gewertet; ein neuer GO-Checkpoint ist
// fuer einen nicht mehr existierenden Stand weder moeglich noch sinnvoll.
export function blockerAufraeumen() {
  const entfernt = []
  for (const blocker of offeneBlocker()) {
    if (dateiHash(blocker.datei) !== 'FEHLT') continue
    rmSync(path.join(BLOCK, `${blocker.id}.json`), { force: true })
    entfernt.push(blocker.id)
  }
  return entfernt
}

export function blockerAktualisieren() {
  const geschlossen = []
  for (const blocker of offeneBlocker()) {
    const stand = blockerPruefen(blocker)
    if (!stand.frei) continue
    blocker.status = 'geschlossen'
    blocker.erledigt = new Date().toISOString()
    writeFileSync(path.join(BLOCK, `${blocker.id}.json`), `${JSON.stringify(blocker, null, 2)}\n`, 'utf8')
    geschlossen.push(blocker.id)
  }
  return geschlossen
}

// Freigabe fuer geschuetzte Uebergaenge: jede genannte Datei braucht einen
// GO-Checkpoint fuer ihren aktuellen Hash, und kein offener Blocker darf sie
// treffen. blockeAktualisieren laeuft vorher.
export function freigabePruefen(request, dateien) {
  blockerAktualisieren()
  blockerAufraeumen()
  const fehlend = []
  for (const datei of dateien) {
    const ziel = relative(datei)
    const hash = dateiHash(ziel)
    const checkpoint = aktuellerCheckpoint(request, ziel)
    if (!checkpoint || checkpoint.verdict !== 'GO' || checkpoint.hash !== hash) {
      fehlend.push({ datei: ziel, grund: checkpoint ? `kein GO fuer Hash ${hash.slice(0, 12)}` : 'kein Review' })
    }
  }
  for (const blocker of offeneBlocker(request)) {
    if (!blockerPruefen(blocker).frei) fehlend.push({ datei: blocker.datei, grund: `offener Blocker ${blocker.id}` })
  }
  return { ok: fehlend.length === 0, fehlend }
}
