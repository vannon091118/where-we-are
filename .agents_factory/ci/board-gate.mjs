// Board-Grenze fuer die Runtime: kein Modelljob ohne geclaimte Aufgabe.
// Dieses Modul liest nur; geschrieben wird ausschliesslich ueber board.mjs.
import { mkdtempSync, readFileSync, readdirSync, rmSync, writeFileSync } from 'node:fs'
import { tmpdir } from 'node:os'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
export const TASKS = path.join(ROOT, '.agents_factory', 'board', 'tasks')
export const ARBEIT = ['CLAIMED', 'IN_PROGRESS']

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

function selbsttest() {
  const dir = mkdtempSync(path.join(tmpdir(), 'board-gate-'))
  const schreibe = (aufgabe) => writeFileSync(path.join(dir, `${aufgabe.id}.json`), `${JSON.stringify(aufgabe)}\n`, 'utf8')
  try {
    if (startGrund('x', dir).ok) throw new Error('leeres Board darf keinen Start erlauben')
    schreibe({ id: 'T-1', rolle: 'x', status: 'QUEUED' })
    const wartend = startGrund('x', dir)
    if (wartend.ok || !wartend.grund.includes('board.mjs --claim')) throw new Error(`QUEUED muss claimen verlangen: ${wartend.grund}`)
    schreibe({ id: 'T-2', rolle: 'y', status: 'CLAIMED' })
    if (startGrund('x', dir).ok) throw new Error('fremder Claim darf nicht gelten')
    schreibe({ id: 'T-1', rolle: 'x', status: 'IN_PROGRESS' })
    const offen = startGrund('x', dir)
    if (!offen.ok || offen.aufgabe.id !== 'T-1') throw new Error('IN_PROGRESS muss starten und T-1 melden')
    if (startGrund('z', dir).grund.includes('board.mjs --claim')) throw new Error('Rolle ohne Aufgabe braucht andere Meldung')
    console.log('BOARD-GATE: SELFTEST PASS (5 Faelle)')
  } finally {
    rmSync(dir, { recursive: true, force: true })
  }
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  if (process.argv.includes('--self-test')) {
    selbsttest()
  } else {
    const rolle = process.argv[2]
    if (!rolle) {
      console.log('Aufruf: node .agents_factory/ci/board-gate.mjs --self-test | <rolle>')
      process.exit(2)
    }
    const grenze = startGrund(rolle)
    console.log(grenze.ok ? `BOARD-GATE: offen ${grenze.aufgabe.id}` : `BOARD-GATE: BLOCK ${grenze.grund}`)
    process.exit(grenze.ok ? 0 : 1)
  }
}
