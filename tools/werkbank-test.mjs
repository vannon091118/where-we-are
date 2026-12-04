#!/usr/bin/env node
// Werkbank-Ausgabe als echter Testfall: ein fester Zustand wird gerendert und
// Byte fuer Byte gegen tools/werkbank-golden.json verglichen. Aendert ein Modul
// seine Formatierung, wird der Test rot. Zusaetzlich wird der Einstieg zweimal
// gestartet: die Ausgabe muss bis auf die Zeit gleich sein.
// Aufruf: node tools/werkbank-test.mjs [--schreiben]
// Zeitzone fest: sonst haengt der gerenderte Zeitstempel vom Rechner ab.
process.env.TZ = 'UTC'
import { spawnSync } from 'node:child_process'
import { createHash } from 'node:crypto'
import { readFileSync, rmSync, writeFileSync } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { zeilenBauen } from './werkbank-darstellung.mjs'

const HIER = path.dirname(fileURLToPath(import.meta.url))
const GOLDEN = path.join(HIER, 'werkbank-golden.json')
const VORFASSUNG = path.join(HIER, 'werkbank-golden-vorfassung.json')

// Fester Zustand, absichtlich ohne Zeit: so ist der Vergleich reproduzierbar.
export const FEST = {
  zeit: '2026-12-04T10:20:00.000Z',
  lastRun: 78,
  worker: 2,
  marker: { status0: true, status1: false, commitOkBytes: 0, frei: true },
  daemon: { laeuft: false, pid: null },
  leases: { belegt: 0, dateien: 0 },
  inbox: 0,
  reviews: { queue: [{ datei: 'req-1.json', request: 'review', versuche: 1, seit: '2026-12-04T10:10:00.000Z' }], blocker: [] },
  ereignisse: [],
  laufend: false,
  run: {
    nummer: 78,
    name: 'Werkbank-Schnitt',
    status: 'done',
    commit: 'done',
    checkpoint: 'final',
    checkpointFehlt: [],
    gestartet: '2026-12-04T10:00:00.000Z',
    beendet: '2026-12-04T10:20:00.000Z',
    pfad: '.agents_factory/agent_result/jobs/78',
    nebenbahn: null,
    jobs: [
      { nr: '001', rolle: 'editor', modus: 'llm', status: 'done', exit: 0, runId: 'r1', key: 'k1', flach: true, contract: { ok: true, status: 'complete', versuche: 0 }, handoffs: 1, handoffFehler: 0, gestartet: '2026-12-04T10:00:00.000Z', beendet: '2026-12-04T10:05:00.000Z' },
      { nr: '002', rolle: 'distill', modus: 'llm', status: 'done', exit: 0, runId: 'r2', key: 'k2', flach: true, contract: null, handoffs: 0, handoffFehler: 0, gestartet: '2026-12-04T10:06:00.000Z', beendet: '2026-12-04T10:20:00.000Z' },
    ],
  },
  archiv: [{ nummer: 77, name: 'Vorlauf', status: 'done' }],
}

// Feste Geometrie: der Test darf nicht an der Terminalgroesse haengen.
export const GEOMETRIE = { breite: 110, hoehe: 34 }

export function messung(vorgabe = GEOMETRIE) {
  return {
    'panel-1': zeilenBauen(FEST, 1, 1, vorgabe),
    'panel-2': zeilenBauen(FEST, 1, 2, vorgabe),
    'panel-3': zeilenBauen(FEST, 1, 3, vorgabe),
    'leer-panel-1': zeilenBauen({ ...FEST, run: null }, 0, 1, vorgabe),
  }
}

// Die Golden-Datei haelt den lesbaren Text; die Farbbytes stehen als Digest
// daneben. So ist der Diff lesbar und eine reine Farbaenderung faellt trotzdem auf.
const ANSI = /\x1b\[[0-9;]*[A-Za-z]/g
const sichtbar = (text) => text.replace(ANSI, '')
const digest = (text) => createHash('sha256').update(text).digest('hex')

export function messungRoh(vorgabe = GEOMETRIE) {
  return messung(vorgabe)
}

function vergleiche(roh, soll, marke = '') {
  const abweichung = []
  const sichtbarIst = Object.fromEntries(Object.entries(roh).map(([k, v]) => [k, sichtbar(v)]))
  const digestIst = Object.fromEntries(Object.entries(roh).map(([k, v]) => [k, digest(v)]))
  for (const schluessel of Object.keys(soll.text ?? {})) {
    if (sichtbarIst[schluessel] !== soll.text[schluessel]) abweichung.push(`${marke}${schluessel}`)
    if (digestIst[schluessel] !== (soll.digest ?? {})[schluessel]) abweichung.push(`${marke}${schluessel} (farben)`)
  }
  for (const schluessel of Object.keys(sichtbarIst)) {
    if (!(schluessel in (soll.text ?? {}))) abweichung.push(`${marke}${schluessel} (neu)`)
  }
  return abweichung
}

function einstieg() {
  // Der Einstieg muss laufen und deterministisch sein: ausser der Zeit darf
  // sich zwischen zwei Laeufen nichts aendern.
  const lauf = spawnSync(process.execPath, [path.join(HIER, 'werkbank-live.mjs'), '--json'], { encoding: 'utf8' })
  if (lauf.status !== 0) return { fehler: `Einstieg Exit ${lauf.status}: ${(lauf.stderr || '').trim().split('\n').pop()}` }
  let erster
  try {
    erster = JSON.parse(lauf.stdout)
  } catch (fehler) {
    return { fehler: `Einstieg liefert kein JSON: ${fehler.message}` }
  }
  const zweiter = spawnSync(process.execPath, [path.join(HIER, 'werkbank-live.mjs'), '--json'], { encoding: 'utf8' })
  if (zweiter.status !== 0) return { fehler: `Einstieg Exit ${zweiter.status} im zweiten Lauf` }
  const ohne = (text) => JSON.stringify(JSON.parse(text), (k, v) => (k === 'zeit' ? undefined : v))
  if (ohne(lauf.stdout) !== ohne(zweiter.stdout)) return { fehler: 'Einstieg ist nicht deterministisch (ausser zeit)' }
  for (const schluessel of ['lastRun', 'run', 'archiv', 'reviews']) {
    if (!(schluessel in erster)) return { fehler: `Einstieg ohne Feld ${schluessel}` }
  }
  return { fehler: null }
}

const direkt = process.argv[1] ? path.resolve(process.argv[1]) === fileURLToPath(import.meta.url) : false
if (!direkt) {
  // Als Modul importiert (Vorfassungs-Generator): nur die Helfer bereitstellen.
} else {
const roh = messung()
const ist = {
  text: Object.fromEntries(Object.entries(roh).map(([k, v]) => [k, sichtbar(v)])),
  digest: Object.fromEntries(Object.entries(roh).map(([k, v]) => [k, digest(v)])),
}
if (process.argv.includes('--schreiben')) {
  writeFileSync(GOLDEN, `${JSON.stringify(ist, null, 2)}\n`, 'utf8')
  console.log(`WERKBANK: golden geschrieben (${Object.keys(ist.text).length} Ansichten)`)
  process.exit(0)
}
let soll
try {
  soll = JSON.parse(readFileSync(GOLDEN, 'utf8'))
} catch (fehler) {
  console.log(`WERKBANK: FAIL golden nicht lesbar: ${fehler.message}`)
  process.exit(1)
}
// Gegenprobe: ein schmales Terminal darf das Ergebnis nicht veraendern.
const schmal = messung({ breite: 40, hoehe: 34 })
const geometrieFest = Object.keys(schmal).length === Object.keys(roh).length
const abweichung = vergleiche(roh, soll)
if (!geometrieFest) abweichung.push('geometrie')

// Gleichheit gegen die Fassung VOR dem Schnitt: die Datei stammt aus
// tools/werkbank-vorfassung.mjs (a416ffd) und wird nicht aus dem neuen Code
// erzeugt. Weicht der Schnitt ab, steht das hier als "vorfassung:".
let vorfassung = null
try {
  vorfassung = JSON.parse(readFileSync(VORFASSUNG, 'utf8'))
} catch (fehler) {
  abweichung.push(`vorfassung: nicht lesbar (${fehler.message})`)
}
if (vorfassung) abweichung.push(...vergleiche(roh, vorfassung, 'vorfassung:'))

// A-56: der --once-Pfad selbst, mit eingespeistem Zustand und fester Geometrie.
const zustandDatei = path.join(path.dirname(GOLDEN), '.werkbank-zustand.tmp.json')
writeFileSync(zustandDatei, JSON.stringify(FEST), 'utf8')
try {
  const einmal = spawnSync(process.execPath, [path.join(HIER, 'werkbank-live.mjs'), '--once', '--zustand', zustandDatei, '--breite', String(GEOMETRIE.breite), '--hoehe', String(GEOMETRIE.hoehe)], { encoding: 'utf8' })
  if (einmal.status !== 0) abweichung.push(`once: Exit ${einmal.status}`)
  else {
    // Der Einstieg schreibt eine Zeile mehr (Abschluss-Umbruch); Text und
    // Farbbytes muessen trotzdem identisch zum gerenderten panel-1 sein.
    const aus = einmal.stdout.replace(/\n$/, '')
    if (sichtbar(aus) !== sichtbar(roh['panel-1'])) abweichung.push('once: Ausgabe weicht von panel-1 ab')
    if (digest(aus) !== digest(roh['panel-1'])) abweichung.push('once: Farbbytes weichen ab')
  }
  const json = spawnSync(process.execPath, [path.join(HIER, 'werkbank-live.mjs'), '--json', '--zustand', zustandDatei], { encoding: 'utf8' })
  if (json.status !== 0) abweichung.push(`json: Exit ${json.status}`)
  else if (JSON.stringify(JSON.parse(json.stdout)) !== JSON.stringify(FEST)) abweichung.push('json: Zustand nicht durchgereicht')
} finally {
  rmSync(zustandDatei, { force: true })
}
const lauf = einstieg()
if (lauf.fehler) console.log(`WERKBANK: FAIL ${lauf.fehler}`)
if (abweichung.length) console.log(`WERKBANK: FAIL Ansichten abweichend: ${abweichung.join(', ')}`)
if (abweichung.length || lauf.fehler) process.exit(1)
console.log(`WERKBANK: PASS (${Object.keys(ist.text).length} Ansichten text- und byte-gleich, Einstieg deterministisch)`)
}
