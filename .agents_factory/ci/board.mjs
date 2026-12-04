// Agent Board: eine Datei je Task, atomar geschrieben, mit exklusivem Claim und
// festem Statusfluss. Ein Claim ist eine Reservierung per Dateiexistenz; die PID
// darin entscheidet nur, wer einen fremden Claim raeumen darf. Kein Polling.
import { closeSync, existsSync, mkdirSync, openSync, readFileSync, readdirSync, renameSync, rmSync, writeSync } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { pruefeLease } from './leases.mjs'
import { ARBEIT, STATUS, UEBERGAENGE, kette } from './board-regeln.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
// --root zeigt das Board auf eine andere Ablage; Rollen bleiben die des Baums,
// damit ein Pruefboard dieselben Rollendateien sieht wie der Betrieb.
let BOARD = path.join(ROOT, '.agents_factory', 'board')
let TASKS = path.join(BOARD, 'tasks')
let CLAIMS = path.join(BOARD, 'claims')
const ROLLEN = path.join(ROOT, '.agents_factory', 'roles')
const SCHALTER = new Set(['liste', 'pruefen', 'frei', 'hilfe', 'claim', 'set'])
const SLOTS = 6
const PFLICHT = ['id', 'titel', 'prioritaet', 'status', 'rolle', 'slot', 'agent', 'ziel', 'abnahme', 'dateien',
  'abhaengigkeiten', 'quellen', 'fortschritt', 'ergebnis', 'belege', 'fragen', 'blocker', 'naechste_aktion', 'verlauf']
const FELDER = { beleg: 'belege', frage: 'fragen', blocker: 'blocker' }
const ERLAUBT = new Set(['id', 'status', 'agent', 'slot', 'fortschritt', 'ergebnis', 'naechste_aktion', 'beleg', 'frage', 'blocker'])

function argumente(argv) {
  const werte = { beleg: [], frage: [], blocker: [] }
  for (let i = 0; i < argv.length; i += 1) {
    const wort = argv[i]
    if (!wort.startsWith('--')) throw new Error(`unerwartetes Argument: ${wort}`)
    const name = wort.slice(2)
    if (SCHALTER.has(name)) {
      werte[name] = true
      continue
    }
    if (name === 'force') {
      werte.force = true
      continue
    }
    if (name === 'root') {
      const ziel = argv[i + 1]
      if (ziel === undefined || ziel.startsWith('--')) throw new Error('--root braucht einen Wert')
      i += 1
      werte.root = ziel
      continue
    }
    if (!ERLAUBT.has(name)) throw new Error(`unbekanntes Flag: --${name}`)
    const wert = argv[i + 1]
    if (wert === undefined || wert.startsWith('--')) throw new Error(`--${name} braucht einen Wert`)
    i += 1
    if (name in werte) werte[name].push(wert)
    else werte[name] = wert
  }
  return werte
}

function pruefeId(id) {
  if (!/^T-\d{2}$/.test(String(id ?? ''))) throw new Error(`ungueltige Task-ID: ${id}`)
  return id
}

function taskPfad(id) {
  return path.join(TASKS, `${pruefeId(id)}.json`)
}

function claimPfad(id) {
  return path.join(CLAIMS, `${pruefeId(id)}.lock`)
}

function lese(id) {
  return JSON.parse(readFileSync(taskPfad(id), 'utf8'))
}

function schreibe(task) {
  const ziel = taskPfad(task.id)
  mkdirSync(CLAIMS, { recursive: true })
  const temp = path.join(CLAIMS, `.tmp-${task.id}-${process.pid}.json`)
  try {
    writeSync(openSync(temp, 'w'), `${JSON.stringify(task, null, 2)}\n`)
    renameSync(temp, ziel)
  } catch (fehler) {
    rmSync(temp, { force: true })
    throw fehler
  }
}

function ids() {
  mkdirSync(TASKS, { recursive: true })
  return readdirSync(TASKS).filter((n) => /^T-\d{2}\.json$/.test(n)).map((n) => n.slice(0, 4)).sort()
}

function rolleVorhanden(rolle) {
  return existsSync(path.join(ROLLEN, `${rolle}.txt`))
}

function reserviert(id) {
  return existsSync(claimPfad(id))
}

function inhaber(id) {
  try {
    return JSON.parse(readFileSync(claimPfad(id), 'utf8'))
  } catch {
    return null
  }
}

function belege(task) {
  task.verlauf = task.verlauf ?? []
  task.verlauf.push({ status: task.status, am: new Date().toISOString(), von: task.agent ?? 'main' })
  return task
}

function setze(werte) {
  const task = lese(werte.id)
  const vorher = task.status
  const neu = werte.status
  if (neu) {
    if (!STATUS.includes(neu)) throw new Error(`unbekannter Status: ${neu}`)
    if (!UEBERGAENGE[vorher].includes(neu)) throw new Error(`Statuswechsel ${vorher} -> ${neu} ist nicht erlaubt`)
  }
  if (werte.agent) task.agent = werte.agent
  if (werte.slot) {
    const slot = Number(werte.slot)
    if (!Number.isInteger(slot) || slot < 1 || slot > SLOTS) throw new Error(`--slot muss 1..${SLOTS} sein`)
    for (const andere of ids()) {
      if (andere === task.id) continue
      const t = lese(andere)
      if (t.slot === slot && ARBEIT.includes(t.status)) throw new Error(`Slot ${slot} ist durch ${andere} belegt`)
    }
    task.slot = slot
  }
  for (const feld of ['fortschritt', 'ergebnis', 'naechste_aktion']) {
    if (werte[feld]) task[feld] = werte[feld]
  }
  for (const [flagge, zielFeld] of Object.entries(FELDER)) {
    if (werte[flagge].length) task[zielFeld] = [...(task[zielFeld] ?? []), ...werte[flagge]]
  }
  const offen = inhaber(task.id)
  const ziel = neu ?? vorher
  if (ARBEIT.includes(ziel) && !offen) {
    throw new Error(`${task.id} braucht einen Claim fuer Status ${ziel}; erst --claim`)
  }
  if (offen && offen.agent !== (werte.agent ?? task.agent) && !werte.force) {
    throw new Error(`${task.id} gehoert ${offen.agent}; fremdes Ergebnis nur mit --force`)
  }
  for (const zeile of werte.beleg) {
    if (!/=>\s*Exit\s+-?\d+/.test(zeile)) throw new Error(`Beleg ohne "=> Exit <n>": ${zeile}`)
  }
  if (neu) task.status = neu
  if (task.status === 'REVIEW' || task.status === 'DONE') {
    if (!task.ergebnis) throw new Error(`${task.id}: ${task.status} ohne Ergebnis`)
    if (!(task.belege ?? []).length) throw new Error(`${task.id}: ${task.status} ohne Beleg`)
  }
  // Nur eine echte Statusaenderung ist ein Verlaufseintrag. Ein reines
  // --fortschritt/--beleg darf keinen Uebergang IN_PROGRESS -> IN_PROGRESS
  // erzeugen; genau das hat das Board vorher rot gemacht.
  if (neu && neu !== vorher) belege(task)
  schreibe(task)
  // Wer den Arbeitsstatus verlaesst, gibt den Slot frei: BLOCKED, FAILED und
  // QUEUED halten keinen Platz und keine Claimdatei.
  if (!ARBEIT.includes(task.status)) frei({ id: task.id, force: true })
  return `${task.id} ${task.status}${task.agent ? ` (${task.agent})` : ''}`
}

function claim(werte) {
  mkdirSync(CLAIMS, { recursive: true })
  const task = lese(werte.id)
  const agent = werte.agent
  const slot = Number(werte.slot)
  if (!agent) throw new Error('--agent fehlt')
  if (!Number.isInteger(slot) || slot < 1 || slot > SLOTS) throw new Error(`--slot muss 1..${SLOTS} sein`)
  if (!['QUEUED', 'BLOCKED', 'CLAIMED'].includes(task.status)) {
    throw new Error(`${task.id} ist ${task.status}; Claim nur aus QUEUED, BLOCKED oder CLAIMED ohne Claim`)
  }
  for (const ab of task.abhaengigkeiten ?? []) {
    const vorher = lese(ab)
    if (vorher.status !== 'DONE') throw new Error(`${task.id} haengt an ${ab} (${vorher.status})`)
  }
  for (const andere of ids()) {
    if (andere === task.id) continue
    const t = lese(andere)
    if (t.slot === slot && ARBEIT.includes(t.status)) throw new Error(`Slot ${slot} ist durch ${andere} belegt`)
  }
  if (reserviert(task.id)) {
    if (!werte.force) throw new Error(`${task.id} ist bereits belegt; fremden Claim nur mit --force`)
    const alt = inhaber(task.id)
    if (alt && pruefeLease(claimPfad(task.id)) === 'belegt') {
      throw new Error(`${task.id} wird von einem lebenden Prozess gehalten (${alt.agent}, pid ${alt.pid})`)
    }
    rmSync(claimPfad(task.id), { force: true })
  }
  let fd
  try {
    fd = openSync(claimPfad(task.id), 'wx')
  } catch {
    throw new Error(`${task.id} wurde im selben Moment von einem anderen Agenten belegt`)
  }
  writeSync(fd, `${JSON.stringify({ pid: process.pid, agent, slot, am: new Date().toISOString() })}\n`)
  closeSync(fd)
  const vorher = task.status
  task.status = 'CLAIMED'
  task.agent = agent
  task.slot = slot
  if (vorher !== 'CLAIMED') belege(task)
  schreibe(task)
  return `${task.id} CLAIMED slot=${slot} agent=${agent}${vorher === 'CLAIMED' ? ' (Claim repariert)' : ''}`
}

function frei(werte) {
  const id = pruefeId(werte.id)
  if (!reserviert(id)) return `${id} frei (kein Claim)`
  const roh = inhaber(id)
  if (roh && roh.pid !== process.pid && pruefeLease(claimPfad(id)) === 'belegt' && !werte.force) {
    throw new Error(`${id} ist von ${roh.agent} (pid ${roh.pid}) belegt; nur mit --force raeumen`)
  }
  rmSync(claimPfad(id), { force: true })
  return `${id} frei`
}

function pruefen() {
  mkdirSync(CLAIMS, { recursive: true })
  const fehler = []
  const gesehen = new Set()
  const slots = new Map()
  const alle = ids()
  for (const id of alle) {
    let task
    try {
      task = lese(id)
    } catch (f) {
      fehler.push(`${id}: nicht lesbar (${f.message})`)
      continue
    }
    for (const feld of PFLICHT) if (!(feld in task)) fehler.push(`${id}: Feld ${feld} fehlt`)
    if (gesehen.has(task.id)) fehler.push(`${id}: doppelte ID`)
    gesehen.add(id)
    if (task.id !== id) fehler.push(`${id}: ID im Inhalt ist ${task.id}`)
    if (!STATUS.includes(task.status)) fehler.push(`${id}: Status ${task.status} unbekannt`)
    if (!['P0', 'P1', 'P2'].includes(task.prioritaet)) fehler.push(`${id}: Prioritaet ${task.prioritaet} ungueltig`)
    if (!rolleVorhanden(task.rolle)) fehler.push(`${id}: Rolle ${task.rolle} hat keine Datei in roles/`)
    const verlauf = task.verlauf ?? []
    if (!verlauf.length) fehler.push(`${id}: leerer Verlauf`)
    else if (verlauf[verlauf.length - 1].status !== task.status) fehler.push(`${id}: Verlauf endet nicht im Status`)
    for (let i = 1; i < verlauf.length; i += 1) {
      if (!(UEBERGAENGE[verlauf[i - 1].status] ?? []).includes(verlauf[i].status)) {
        fehler.push(`${id}: Verlauf ${verlauf[i - 1].status} -> ${verlauf[i].status} ist unerlaubt`)
      }
    }
    const belegt = reserviert(id)
    if (ARBEIT.includes(task.status) && !belegt) fehler.push(`${id}: ${task.status} ohne Claim`)
    if (!ARBEIT.includes(task.status) && belegt) fehler.push(`${id}: Claim ohne Arbeit (${task.status})`)
    if (ARBEIT.includes(task.status)) {
      if (slots.has(task.slot)) fehler.push(`${id}: Slot ${task.slot} doppelt (${slots.get(task.slot)})`)
      slots.set(task.slot, id)
      if (!task.agent) fehler.push(`${id}: ${task.status} ohne Agent`)
    }
    if (['REVIEW', 'DONE'].includes(task.status) && (!task.ergebnis || !(task.belege ?? []).length)) {
      fehler.push(`${id}: ${task.status} ohne Ergebnis oder Beleg`)
    }
    for (const ab of task.abhaengigkeiten ?? []) {
      if (!alle.includes(ab)) fehler.push(`${id}: Abhaengigkeit ${ab} existiert nicht`)
    }
    for (const unerlaubt of ['beleg', 'frage']) {
      if (unerlaubt in task) fehler.push(`${id}: Feld ${unerlaubt} statt ${FELDER[unerlaubt]}`)
    }
  }
  for (const name of readdirSync(CLAIMS).filter((n) => n.endsWith('.lock'))) {
    if (!gesehen.has(name.replace('.lock', ''))) fehler.push(`claims/${name}: Claim ohne Task`)
  }
  return fehler
}

function liste() {
  const zeilen = ['| Task | Prio | Status | Slot | Agent | Rolle | Ziel |', '|---|---|---|---|---|---|---|']
  for (const id of ids()) {
    const t = lese(id)
    const slot = ARBEIT.includes(t.status) ? t.slot : '-'
    zeilen.push(`| ${t.id} | ${t.prioritaet} | ${t.status} | ${slot} | ${t.agent ?? '-'} | ${t.rolle} | ${String(t.ziel ?? '').replace(/\|/g, '/').slice(0, 80)} |`)
  }
  return zeilen.join('\n')
}

function hilfe() {
  return ['Board: node .agents_factory/ci/board.mjs <befehl>',
    '  --liste                                        Board als Markdown',
    '  --pruefen                                      Invarianten pruefen (Exit 1 bei Fehler)',
    '  --id T-01 --claim --agent X --slot 1 [--force]',
    '  --id T-01 --set --status IN_PROGRESS [--fortschritt ...] [--beleg ...] [--frage ...] [--blocker ...]',
    '  --id T-01 --frei [--force]',
    '  --root <verzeichnis>                           Board aus einer anderen Ablage lesen'].join('\n')
}

try {
  const werte = argumente(process.argv.slice(2))
  if (werte.root) {
    BOARD = path.resolve(werte.root, '.agents_factory', 'board')
    TASKS = path.join(BOARD, 'tasks')
    CLAIMS = path.join(BOARD, 'claims')
  }
  if (!process.argv.slice(2).length || werte.hilfe) console.log(hilfe())
  if (werte.pruefen) {
    const fehler = pruefen()
    for (const f of fehler) console.log(`FEHLER ${f}`)
    console.log(fehler.length ? `BOARD: FAIL (${fehler.length})` : 'BOARD: PASS')
    process.exit(fehler.length ? 1 : 0)
  }
  if (werte.claim) console.log(claim(werte))
  if (werte.set) console.log(setze(werte))
  if (werte.frei) console.log(frei(werte))
  if (werte.liste) console.log(liste())
} catch (fehler) {
  console.log(`BOARD: BLOCK ${fehler.message}`)
  process.exit(1)
}
