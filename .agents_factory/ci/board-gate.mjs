// Board-Grenze fuer die Runtime: kein Start ohne geclaimte Aufgabe und kein
// Abschluss ohne Eintrag in der Taskdatei. Geschrieben wird atomar; der
// Statusfluss kommt aus board-regeln.mjs, nicht aus einer zweiten Tabelle.
import { spawnSync } from 'node:child_process'
import { existsSync, mkdirSync, mkdtempSync, readFileSync, readdirSync, renameSync, rmSync, writeFileSync } from 'node:fs'
import { tmpdir } from 'node:os'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { ARBEIT, kette } from './board-regeln.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
export const TASKS = path.join(ROOT, '.agents_factory', 'board', 'tasks')
export const CLAIMS = path.join(ROOT, '.agents_factory', 'board', 'claims')
export const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')

export function aufgaben(dir = TASKS) {
  let namen
  try {
    namen = readdirSync(dir).filter((n) => n.endsWith('.json'))
  } catch {
    return []
  }
  const liste = []
  for (const name of namen.sort()) {
    try {
      liste.push(JSON.parse(readFileSync(path.join(dir, name), 'utf8')))
    } catch {
      // Unlesbare Aufgabe ist Sache von board.mjs --pruefen, nicht der Startgrenze.
    }
  }
  return liste
}

export function offeneAufgabe(rolle, dir = TASKS) {
  return aufgaben(dir).find((t) => t.rolle === rolle && ARBEIT.includes(t.status)) ?? null
}

export function aufgabeMitId(id, dir = TASKS) {
  return aufgaben(dir).find((t) => t.id === id) ?? null
}

// Ein Start ohne Aufgabe ist ein Start ohne Auftrag. Die Meldung nennt die
// Aufgabe, die zu claimen ist, oder sagt, dass keine existiert.
export function startGrund(rolle, dir = TASKS) {
  const offen = offeneAufgabe(rolle, dir)
  if (offen) return { ok: true, aufgabe: offen }
  const wartend = aufgaben(dir).filter((t) => t.rolle === rolle && ['QUEUED', 'BLOCKED'].includes(t.status))
  if (wartend.length) {
    return { ok: false, grund: `Rolle ${rolle} hat keine geclaimte Aufgabe; offen sind ${wartend.map((t) => t.id).join(', ')} (board.mjs --claim)` }
  }
  return { ok: false, grund: `Rolle ${rolle} hat keine Aufgabe auf dem Board; erst Task anlegen, sonst kein Start` }
}

export function relBeleg(runId) {
  return `artifacts/agents/runs/${runId}`
}

// Ein Beleg gilt nur, wenn der Run-Ordner wirklich existiert. Ein Pfad in einer
// Zeichenkette ist kein Beleg.
export function belegGilt(beleg, runs = RUNS) {
  const treffer = String(beleg ?? '').match(/^artifacts\/agents\/runs\/([^/]+)$/)
  if (!treffer) return false
  return existsSync(path.join(runs, treffer[1], 'meta.json'))
}

function atomarSchreiben(datei, inhalt) {
  const tmp = `${datei}.${process.pid}.tmp`
  writeFileSync(tmp, inhalt, 'utf8')
  renameSync(tmp, datei)
}

// Abschluss eines Laufs: Statuskette nach REVIEW, Ergebnis und Beleg in die
// Taskdatei, Claim freigeben. Ohne echten Run, ohne Ergebnis oder ausserhalb
// der Arbeit wird nichts geschrieben.
export function abschluss({ boardId, runId, ergebnisDatei, tasks = TASKS, claims = CLAIMS, runs = RUNS, jetzt = new Date().toISOString() }) {
  if (!boardId) return { ok: false, grund: 'Run ohne Board-ID; ein Abschluss ohne Aufgabe ist unzulaessig' }
  if (!/^T-\d{2}$/.test(String(boardId))) return { ok: false, grund: `ungueltige Board-ID: ${boardId}` }
  if (!runId) return { ok: false, grund: 'Run ohne ID' }
  const runDir = path.join(runs, runId)
  const beleg = relBeleg(runId)
  if (!existsSync(path.join(runDir, 'meta.json')) || !belegGilt(beleg, runs)) {
    return { ok: false, grund: `Beleg zeigt ins Leere: ${beleg} hat keine meta.json` }
  }
  const taskDatei = path.join(tasks, `${boardId}.json`)
  if (!existsSync(taskDatei)) return { ok: false, grund: `Aufgabe ${boardId} existiert nicht` }
  const task = JSON.parse(readFileSync(taskDatei, 'utf8'))
  if (!ARBEIT.includes(task.status)) return { ok: false, grund: `Aufgabe ${boardId} ist ${task.status}, nicht in Arbeit` }
  const quelle = ergebnisDatei ?? path.join(runDir, 'result.md')
  let text = ''
  try {
    text = readFileSync(quelle, 'utf8').trim()
  } catch {
    text = ''
  }
  if (!text) return { ok: false, grund: `Ergebnis fehlt: ${path.relative(ROOT, quelle) || quelle}` }
  const weg = kette(task.status, 'REVIEW')
  if (!weg.length) return { ok: false, grund: `kein erlaubter Weg von ${task.status} nach REVIEW` }
  const agent = task.agent ?? task.rolle
  const verlauf = Array.isArray(task.verlauf) ? [...task.verlauf] : []
  for (const status of weg) verlauf.push({ status, am: jetzt, von: agent })
  const neu = {
    ...task,
    status: 'REVIEW',
    ergebnis: text.slice(0, 4000),
    belege: [...new Set([...(task.belege ?? []), beleg])],
    verlauf,
  }
  atomarSchreiben(taskDatei, `${JSON.stringify(neu, null, 2)}\n`)
  const sperre = path.join(claims, `${boardId}.lock`)
  if (existsSync(sperre)) rmSync(sperre, { force: true })
  return { ok: true, id: boardId, status: 'REVIEW', beleg, weg }
}

function selbsttest() {
  const wurzel = mkdtempSync(path.join(tmpdir(), 'board-gate-'))
  const board = path.join(wurzel, '.agents_factory', 'board')
  const tasks = path.join(board, 'tasks')
  const claims = path.join(board, 'claims')
  const runs = path.join(wurzel, 'artifacts', 'agents', 'runs')
  const runId = '2026-01-01T00-00-00-basher-aaaaaa'
  const faelle = []
  const pruefe = (name, bedingung) => {
    if (!bedingung) throw new Error(`Fall ${name} verletzt`)
    faelle.push(name)
  }
  try {
    mkdirSync(tasks, { recursive: true })
    mkdirSync(claims, { recursive: true })
    mkdirSync(path.join(runs, runId), { recursive: true })
    const aufgabe = (status, verlauf) => ({
      id: 'T-90', titel: 'Probe', prioritaet: 'P0', status, rolle: 'basher', slot: 5, agent: 'basher',
      ziel: 'Schreibpfad pruefen', abnahme: ['Beleg'], dateien: [], abhaengigkeiten: [], quellen: [],
      fortschritt: '', ergebnis: '', belege: [], fragen: [], blocker: [], naechste_aktion: '', verlauf,
    })
    const schreibeAufgabe = (daten) => writeFileSync(path.join(tasks, 'T-90.json'), `${JSON.stringify(daten, null, 2)}\n`, 'utf8')
    const claim = (id) => writeFileSync(path.join(claims, `${id}.lock`), `${JSON.stringify({ pid: process.pid, agent: 'basher', slot: 5, am: new Date().toISOString() })}\n`, 'utf8')

    pruefe('leeres Board blockt', !startGrund('basher', tasks).ok)
    schreibeAufgabe(aufgabe('QUEUED', [{ status: 'QUEUED', am: '2026-01-01T00:00:00Z', von: 'main' }]))
    const wartend = startGrund('basher', tasks)
    pruefe('QUEUED verlangt claim', !wartend.ok && wartend.grund.includes('board.mjs --claim'))

    schreibeAufgabe(aufgabe('CLAIMED', [
      { status: 'QUEUED', am: '2026-01-01T00:00:00Z', von: 'main' },
      { status: 'CLAIMED', am: '2026-01-01T00:01:00Z', von: 'basher' },
    ]))
    claim('T-90')
    const start = startGrund('basher', tasks)
    pruefe('Claim erlaubt Start', start.ok && start.aufgabe.id === 'T-90')

    const ohneBeleg = abschluss({ boardId: 'T-90', runId: 'gibtsnicht', tasks, claims, runs })
    pruefe('Beleg ins Leere blockt', !ohneBeleg.ok && ohneBeleg.grund.includes('Beleg zeigt ins Leere'))

    writeFileSync(path.join(runs, runId, 'meta.json'), `${JSON.stringify({ id: runId, rolle: 'basher' })}\n`, 'utf8')
    pruefe('Run ohne Ergebnis blockt', !abschluss({ boardId: 'T-90', runId, tasks, claims, runs }).ok)

    const ergebnis = path.join(runs, runId, 'result.md')
    writeFileSync(ergebnis, '# basher\n\nBEFUND-4711: Board-Schleife geschlossen\n', 'utf8')
    const fertig = abschluss({ boardId: 'T-90', runId, tasks, claims, runs, jetzt: '2026-01-01T01:00:00Z' })
    pruefe('Abschluss schreibt', fertig.ok && fertig.status === 'REVIEW')
    const danach = JSON.parse(readFileSync(path.join(tasks, 'T-90.json'), 'utf8'))
    pruefe('Status REVIEW', danach.status === 'REVIEW')
    pruefe('ergebnis gesetzt', danach.ergebnis.includes('BEFUND-4711'))
    pruefe('Beleg gesetzt', danach.belege.includes(relBeleg(runId)) && belegGilt(relBeleg(runId), runs))
    pruefe('Verlauf endet REVIEW', danach.verlauf[danach.verlauf.length - 1].status === 'REVIEW')
    pruefe('Claim freigegeben', !existsSync(path.join(claims, 'T-90.lock')))
    const board = spawnSync(process.execPath, [path.join(ROOT, '.agents_factory', 'ci', 'board.mjs'), '--pruefen', '--root', wurzel], { cwd: ROOT, encoding: 'utf8' })
    pruefe('board --pruefen gruen', board.status === 0 && /BOARD: PASS/.test(board.stdout))
    pruefe('zweiter Abschluss blockt', !abschluss({ boardId: 'T-90', runId, tasks, claims, runs }).ok)
    console.log(`BOARD-GATE: SELFTEST PASS (${faelle.length} Faelle)`)
  } finally {
    rmSync(wurzel, { recursive: true, force: true })
  }
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  if (process.argv.includes('--self-test')) {
    selbsttest()
    process.exit(0)
  }
  const rolle = process.argv[2]
  if (!rolle) {
    console.log('Aufruf: node .agents_factory/ci/board-gate.mjs --self-test | <rolle>')
    process.exit(2)
  }
  const grenze = startGrund(rolle)
  console.log(grenze.ok ? `BOARD-GATE: offen ${grenze.aufgabe.id}` : `BOARD-GATE: BLOCK ${grenze.grund}`)
  process.exit(grenze.ok ? 0 : 1)
}
