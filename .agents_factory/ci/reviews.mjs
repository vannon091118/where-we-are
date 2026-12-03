// Review-Checkpoints: GO gilt nur fuer exakt einen Datei-Hash. NO_GO erzeugt
// einen persistenten Blocker mit Fix-TODO; aufgehoben wird er nur durch einen
// neuen GO fuer denselben Dateistand UND einen abgehakten Fix-TODO.
// Ein Reviewer-Ergebnis ist ein strukturierter Vertrag, kein Texttreffer.
import { createHash } from 'node:crypto'
import { existsSync, linkSync, mkdirSync, readFileSync, readdirSync, renameSync, rmSync, writeFileSync } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

export const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
export const BASIS = path.join(ROOT, '.agents_factory')
// Tests und isolierte Laeufe duerfen den Produktions-State nicht anfassen.
// Der Override gilt fuer alle Schreiber unter state/, inklusive Request-Datei.
export let STATE_BASIS = process.env.AGENT_STATE_DIR ? path.resolve(process.env.AGENT_STATE_DIR) : path.join(BASIS, 'state')
export let STATE = path.join(STATE_BASIS, 'reviews')
const MAX_VERSUCHE = 3

export const REVIEW_SCHEMA = 'factory.review/v1'

// Der State-Pfad wird bei jedem Zugriff aus der Umgebung gelesen. Ein Test
// darf AGENT_STATE_DIR deshalb auch erst nach dem Import setzen.
export function statePfade() {
  const basis = process.env.AGENT_STATE_DIR ? path.resolve(process.env.AGENT_STATE_DIR) : path.join(BASIS, 'state')
  if (basis !== STATE_BASIS) {
    STATE_BASIS = basis
    STATE = path.join(basis, 'reviews')
  }
  const state = STATE
  return {
    QUEUE: path.join(state, 'queue'),
    DONE: path.join(state, 'done'),
    CHECK: path.join(state, 'checkpoints'),
    BLOCK: path.join(state, 'blockers'),
    FIXES: path.join(state, 'fixes'),
    INFLIGHT: path.join(state, 'inflight'),
    QUARANTINE: path.join(state, 'quarantine'),
    REQUEST: path.join(STATE_BASIS, 'request.json'),
  }
}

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
  mk(path.dirname(statePfade().REQUEST))
  writeFileSync(statePfade().REQUEST, `${JSON.stringify({ name: sauber, quelle, seit: new Date().toISOString() }, null, 2)}\n`, 'utf8')
  return sauber
}

export function requestLoeschen() {
  try {
    rmSync(statePfade().REQUEST, { force: true })
  } catch {
    // Kein Request-Kontext vorhanden.
  }
}

export function requestLesen() {
  try {
    const daten = JSON.parse(readFileSync(statePfade().REQUEST, 'utf8'))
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
  return path.join(mk(statePfade().CHECK, slug(request)), `${slug(relative(datei))}.json`)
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

function anfrageGueltig(pfad) {
  try {
    const anfrage = JSON.parse(readFileSync(pfad, 'utf8'))
    return Boolean(anfrage?.datei) && anfrage.hash !== 'FEHLT' && dateiHash(anfrage.datei) === anfrage.hash
  } catch {
    return false
  }
}

export function reviewVorhanden() {
  mk(statePfade().QUEUE)
  mk(statePfade().INFLIGHT)
  return [...readdirSync(statePfade().QUEUE), ...readdirSync(statePfade().INFLIGHT)]
    .filter((name) => name.endsWith('.json'))
    .map((name) => (existsSync(path.join(statePfade().QUEUE, name)) ? path.join(statePfade().QUEUE, name) : path.join(statePfade().INFLIGHT, name)))
    .some(anfrageGueltig)
}

// Ein Claim gehoert genau einem Prozess. Kein Timer, kein Heartbeat: Der
// naechste Aufruf ist das Ereignis, das tote Claims aufraeumt.
function pidLebt(pid) {
  if (!Number.isInteger(pid) || pid <= 0) return false
  try {
    process.kill(pid, 0)
    return true
  } catch (fehler) {
    return fehler?.code === 'EPERM'
  }
}

function lockBesitzer(pfad) {
  try {
    return Number(readFileSync(pfad, 'utf8'))
  } catch {
    return NaN
  }
}

function quarantaene(pfad, grund) {
  mk(statePfade().QUARANTINE)
  // Den Eintrag zuerst atomar beanspruchen, dann erst bewerten und ablegen:
  // zwei Aufraeumer duerfen keine zweite Quarantaene-Datei erzeugen.
  const temp = path.join(statePfade().QUARANTINE, `${path.basename(pfad)}.${process.pid}.${Date.now()}.claim`)
  try {
    renameSync(pfad, temp)
  } catch {
    return
  }
  let eintrag = null
  try {
    eintrag = JSON.parse(readFileSync(temp, 'utf8'))
  } catch {
    eintrag = null
  }
  const roh = path.basename(pfad)
  const name = eintrag ? roh : roh.replace(/\.json$/, '.unlesbar.json')
  let ziel = path.join(statePfade().QUARANTINE, name)
  if (existsSync(ziel)) ziel = path.join(statePfade().QUARANTINE, `${path.basename(name, '.json')}.${Date.now()}.json`)
  if (eintrag) {
    eintrag.quarantaene = { grund, zeit: new Date().toISOString() }
    try {
      writeFileSync(temp, `${JSON.stringify(eintrag, null, 2)}\n`, 'utf8')
    } catch {
      // Inhalt bleibt unveraendert; die Quarantaene zaehlt trotzdem.
    }
  }
  try {
    renameSync(temp, ziel)
  } catch {
    rmSync(temp, { force: true })
  }
}

// Ein Lock pro Eintrag, atomar per Hardlink erworben und mit der PID des
// Besitzers gefuellt, bevor er sichtbar wird. recycling() respektiert ihn.
function lockErwerben(name) {
  const lock = path.join(statePfade().INFLIGHT, `${name}.lock`)
  const temp = `${lock}.${process.pid}.${Date.now()}.tmp`
  try {
    writeFileSync(temp, String(process.pid), 'utf8')
    linkSync(temp, lock)
    return lock
  } catch {
    try {
      writeFileSync(lock, String(process.pid), { flag: 'wx' })
      return lock
    } catch {
      return null
    }
  } finally {
    rmSync(temp, { force: true })
  }
}

// Gibt Claims toter Prozesse in die Queue zurueck; nach MAX_VERSUCHE wandern
// sie in die Quarantaene, damit ein kaputter Eintrag nicht ewig blockt.
export function recycling() {
  mk(statePfade().QUEUE)
  mk(statePfade().INFLIGHT)
  // Ein Lock ohne zugehoeriges Inflight-JSON entsteht, wenn der Prozess
  // zwischen Lock-Erwerb und Queue->Inflight-Rename stirbt. Der Queue-Eintrag
  // bleibt liegen; der tote Lock darf ihn nicht dauerhaft blockieren.
  for (const name of readdirSync(statePfade().INFLIGHT).filter((n) => n.endsWith('.lock'))) {
    const json = name.slice(0, -'.lock'.length)
    if (!json.endsWith('.json') || existsSync(path.join(statePfade().INFLIGHT, json))) continue
    const besitzer = lockBesitzer(path.join(statePfade().INFLIGHT, name))
    if (Number.isInteger(besitzer) && pidLebt(besitzer)) continue
    rmSync(path.join(statePfade().INFLIGHT, name), { force: true })
  }
  const frei = []
  for (const name of readdirSync(statePfade().INFLIGHT).filter((n) => n.endsWith('.json'))) {
    const pfad = path.join(statePfade().INFLIGHT, name)
    const lock = path.join(statePfade().INFLIGHT, `${name}.lock`)
    if (existsSync(lock)) {
      const besitzer = lockBesitzer(lock)
      if (!Number.isInteger(besitzer) || pidLebt(besitzer)) continue
      rmSync(lock, { force: true })
    }
    let eintrag
    try {
      eintrag = JSON.parse(readFileSync(pfad, 'utf8'))
    } catch {
      quarantaene(pfad, 'unlesbarer Claim')
      continue
    }
    if (pidLebt(Number(eintrag.pid))) continue
    if (Number(eintrag.versuche ?? 0) >= MAX_VERSUCHE) {
      quarantaene(pfad, `nach ${MAX_VERSUCHE} Versuchen abgebrochen`)
      continue
    }
    try {
      renameSync(pfad, path.join(statePfade().QUEUE, name))
      frei.push(name)
    } catch {
      // Ein anderer Aufraeumer war zuerst da.
    }
  }
  return frei
}

// Der Review-Prozess uebernimmt den Claim mit seiner eigenen PID; stirbt er,
// ist der Claim fuer den naechsten Aufruf erkennbar tot.
export function claimAktualisieren(pfad) {
  const temp = `${pfad}.${process.pid}.tmp`
  try {
    const eintrag = JSON.parse(readFileSync(pfad, 'utf8'))
    eintrag.pid = process.pid
    eintrag.gestartet = new Date().toISOString()
    writeFileSync(temp, `${JSON.stringify(eintrag, null, 2)}\n`, 'utf8')
    renameSync(temp, pfad)
    return eintrag
  } catch {
    rmSync(temp, { force: true })
    return null
  }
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
  const freigegeben = recycling()
  mk(statePfade().QUARANTINE)
  const quarantaeniert = readdirSync(statePfade().QUARANTINE).some((n) => {
    if (!n.endsWith('.json')) return false
    try {
      const eintrag = JSON.parse(readFileSync(path.join(statePfade().QUARANTINE, n), 'utf8'))
      return eintrag?.datei === ziel && eintrag?.hash === hash
    } catch {
      return false
    }
  })
  if (quarantaeniert) {
    // Derselbe Stand bleibt quarantaeniert; eine inhaltliche Aenderung erzeugt
    // einen neuen Hash und damit einen neuen Eintrag.
    return { uebersprungen: true, quarantaene: true, id, hash, datei: ziel, request: kontext }
  }
  const dateiZiel = path.join(statePfade().QUEUE, `${id}.json`)
  const claimZiel = path.join(statePfade().INFLIGHT, `${id}.json`)
  if (existsSync(dateiZiel) || existsSync(claimZiel)) {
    const wieder = freigegeben.includes(`${id}.json`)
    return { uebersprungen: !wieder, id, hash, datei: ziel, request: kontext, ...(wieder ? { wiederaufgenommen: true } : {}) }
  }
  try {
    writeFileSync(
      dateiZiel,
      `${JSON.stringify({ id, request: kontext, kontextFehlt: !request, datei: ziel, hash, rolle, auftrag, angefordert: new Date().toISOString(), versuche: 0 }, null, 2)}\n`,
      { encoding: 'utf8', flag: 'wx' },
    )
  } catch (fehler) {
    if (fehler?.code === 'EEXIST') return { uebersprungen: true, id, hash, datei: ziel, request: kontext }
    throw fehler
  }
  return { id, hash, datei: ziel, request: kontext }
}

export function naechsteReview() {
  recycling()
  const dateien = readdirSync(statePfade().QUEUE).filter((n) => n.endsWith('.json')).sort()
  for (const name of dateien) {
    const lock = lockErwerben(name)
    if (!lock) continue
    try {
      const quelle = path.join(statePfade().QUEUE, name)
      const ziel = path.join(statePfade().INFLIGHT, name)
      if (existsSync(ziel)) continue
      let anfrage
      try {
        anfrage = JSON.parse(readFileSync(quelle, 'utf8'))
      } catch {
        renameSync(quelle, path.join(mk(statePfade().DONE), `${name}.unlesbar`))
        continue
      }
      if (Number(anfrage.versuche ?? 0) >= MAX_VERSUCHE) {
        quarantaene(quelle, `nach ${MAX_VERSUCHE} Versuchen abgebrochen`)
        continue
      }
      anfrage.versuche = Number(anfrage.versuche ?? 0) + 1
      anfrage.pid = process.pid
      anfrage.uebernommen = new Date().toISOString()
      const temp = `${ziel}.${process.pid}.${Date.now()}.tmp`
      try {
        // Erst den Queue-Eintrag atomar auf den neuen Stand ziehen, dann den
        // Namen nach inflight/ bewegen. Kein Fenster mit altem Inhalt.
        writeFileSync(temp, `${JSON.stringify(anfrage, null, 2)}\n`, 'utf8')
        renameSync(temp, quelle)
        renameSync(quelle, ziel)
      } catch {
        rmSync(temp, { force: true })
        continue
      }
      return { ...anfrage, pfad: ziel }
    } finally {
      rmSync(lock, { force: true })
    }
  }
  return null
}

export function queueAbschliessen(anfrage) {
  if (anfrage?.pfad && existsSync(anfrage.pfad)) {
    mk(statePfade().DONE)
    renameSync(anfrage.pfad, path.join(statePfade().DONE, path.basename(anfrage.pfad)))
  }
}

export function reviewErgebnisSpeichern(anfrage, ergebnis) {
  mk(statePfade().DONE)
  const name = path.basename(anfrage.pfad).replace(/\.json$/, '.result.json')
  writeFileSync(path.join(statePfade().DONE, name), `${JSON.stringify({ anfrage: { id: anfrage.id, request: anfrage.request, datei: anfrage.datei, hash: anfrage.hash }, ergebnis, zeit: new Date().toISOString() }, null, 2)}\n`, 'utf8')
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
  return path.join(mk(statePfade().FIXES), `${slug(request)}.md`)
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
  const historie = path.join(statePfade().CHECK, slug(kontext), `${slug(eintrag.datei)}.jsonl`)
  writeFileSync(historie, `${JSON.stringify(eintrag)}\n`, { flag: 'a' })
  writeFileSync(dateiZiel, `${JSON.stringify(eintrag, null, 2)}\n`, 'utf8')
  let blocker = null
  if (eintrag.verdict === 'NO_GO') {
    const id = `RB-${slug(kontext)}-${slug(eintrag.datei)}-${hash.slice(0, 8)}`
    blocker = { id, request: kontext, datei: eintrag.datei, hash, findings: eintrag.findings, status: 'offen', seit: eintrag.zeit }
    blocker.todo = todoZeile(blocker)
    writeFileSync(path.join(mk(statePfade().BLOCK), `${id}.json`), `${JSON.stringify(blocker, null, 2)}\n`, 'utf8')
    const dateiFix = fixesDatei(kontext)
    const vorhanden = existsSync(dateiFix) ? readFileSync(dateiFix, 'utf8') : `# REVIEW-FIX ${kontext}\n\n`
    if (!vorhanden.includes(id)) writeFileSync(dateiFix, `${vorhanden}${blocker.todo}\n`, 'utf8')
  }
  return { checkpoint: eintrag, blocker }
}

export function offeneBlocker(request = '') {
  mk(statePfade().BLOCK)
  const liste = []
  for (const name of readdirSync(statePfade().BLOCK).filter((n) => n.endsWith('.json'))) {
    try {
      const blocker = JSON.parse(readFileSync(path.join(statePfade().BLOCK, name), 'utf8'))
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
    rmSync(path.join(statePfade().BLOCK, `${blocker.id}.json`), { force: true })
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
    writeFileSync(path.join(statePfade().BLOCK, `${blocker.id}.json`), `${JSON.stringify(blocker, null, 2)}\n`, 'utf8')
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
