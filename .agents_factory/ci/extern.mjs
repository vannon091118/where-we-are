#!/usr/bin/env node
// Externe Slots: wenn AGENT_BASE_URL/AGENT_KEYS fehlen oder der Modellspawn
// scheitert, besetzt der Main-Agent die sechs Slots mit dem eingebauten
// Spawn-Werkzeug der Host-Umgebung. Dieser Lauf bekommt dieselben Spuren wie
// ein Modelljob: Board-Claim ueber board.mjs, Run-Ordner mit job.json,
// meta.json, result.md und exit.json unter artifacts/agents/runs/<id>.
// Aufruf:
//   node .agents_factory/ci/extern.mjs --start --id T-23 --slot 1 --agent editor [--erzwingen]
//   node .agents_factory/ci/extern.mjs --ende --run <id> --ergebnis "<text>" [--exit 0]
//   node .agents_factory/ci/extern.mjs --status
import { spawnSync } from 'node:child_process'
import { mkdirSync, readdirSync, readFileSync, writeFileSync } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..', '..')
const RUNS = path.join(ROOT, 'artifacts', 'agents', 'runs')
const BOARD = path.join(ROOT, '.agents_factory', 'ci', 'board.mjs')

function args(argv) {
  const werte = { start: false, ende: false, status: false, erzwingen: false }
  for (let i = 0; i < argv.length; i += 1) {
    const wort = argv[i]
    if (wort === '--start') werte.start = true
    else if (wort === '--ende') werte.ende = true
    else if (wort === '--status') werte.status = true
    else if (wort === '--erzwingen') werte.erzwingen = true
    else if (wort.startsWith('--')) {
      const name = wort.slice(2)
      const ziel = argv[i + 1]
      if (!['id', 'slot', 'agent', 'run', 'ergebnis', 'exit'].includes(name)) throw new Error(`unbekanntes Flag: --${name}`)
      if (ziel === undefined || ziel.startsWith('--')) throw new Error(`--${name} braucht einen Wert`)
      werte[name] = ziel
      i += 1
    } else throw new Error(`unerwartetes Argument: ${wort}`)
  }
  return werte
}

const stempel = () => new Date().toISOString().replace(/[-:.]/g, '').slice(0, 15)

function board(...zeilen) {
  const lauf = spawnSync(process.execPath, [BOARD, ...zeilen], { cwd: ROOT, encoding: 'utf8' })
  const text = `${lauf.stdout ?? ''}${lauf.stderr ?? ''}`.trim()
  return { code: lauf.status ?? 1, text }
}

function start(w) {
  const schluessel = Boolean(process.env.AGENT_BASE_URL || process.env.AGENT_KEYS)
  if (schluessel && !w.erzwingen) {
    throw new Error('Modellschluessel vorhanden: der Modellpfad ist zustaendig; externe Slots nur mit --erzwingen')
  }
  if (!w.id || !w.slot || !w.agent) throw new Error('--start braucht --id, --slot und --agent')
  const claim = board('--id', w.id, '--claim', '--agent', w.agent, '--slot', w.slot, '--force')
  if (claim.code !== 0) throw new Error(`Claim abgelehnt: ${claim.text}`)
  const id = `builtin-${stempel()}-s${w.slot}`
  const dir = path.join(RUNS, id)
  mkdirSync(dir, { recursive: true })
  const job = {
    id,
    modus: 'builtin',
    rolle: w.agent,
    board: w.id,
    slot: Number(w.slot),
    run: null,
    freigaben: [],
    herkunft: 'spawn_agents',
    werkzeuge: 'read,edit',
    gestartet: new Date().toISOString(),
    grund: schluessel
      ? '--erzwingen: Modellpfad bewusst umgangen'
      : 'AGENT_BASE_URL/AGENT_KEYS fehlen; eingebautes Spawn-Werkzeug besetzt den Slot',
  }
  writeFileSync(path.join(dir, 'job.json'), `${JSON.stringify(job, null, 2)}\n`, 'utf8')
  writeFileSync(path.join(dir, 'meta.json'), `${JSON.stringify({ ...job, phase: 'lauf' }, null, 2)}\n`, 'utf8')
  const fortschritt = board('--id', w.id, '--set', '--status', 'IN_PROGRESS', '--fortschritt',
    `externer Slot ${w.slot} (${w.agent}) laeuft als ${id}`)
  if (fortschritt.code !== 0) throw new Error(`Statuswechsel abgelehnt: ${fortschritt.text}`)
  process.stdout.write(`${id}\n`)
}

function ende(w) {
  if (!w.run || !w.ergebnis) throw new Error('--ende braucht --run und --ergebnis')
  const dir = path.join(RUNS, w.run)
  const job = JSON.parse(readFileSync(path.join(dir, 'job.json'), 'utf8'))
  const code = w.exit === undefined ? 0 : Number(w.exit)
  writeFileSync(path.join(dir, 'result.md'), `# ${job.rolle} — ${w.run}\n\n${w.ergebnis}\n`, 'utf8')
  writeFileSync(path.join(dir, 'exit.json'), `${JSON.stringify({ exit: code }, null, 2)}\n`, 'utf8')
  writeFileSync(path.join(dir, 'meta.json'), `${JSON.stringify({ ...job, phase: 'fertig', exit: code }, null, 2)}\n`, 'utf8')
  process.stdout.write(`EXTERN: ${w.run} Exit ${code}\n`)
  return code === 0 ? 0 : code
}

function status() {
  let eintraege = []
  try {
    eintraege = readdirSync(RUNS).filter((name) => name.startsWith('builtin-')).sort()
  } catch {
    return 0
  }
  for (const name of eintraege) {
    let job = {}
    try {
      job = JSON.parse(readFileSync(path.join(RUNS, name, 'job.json'), 'utf8'))
    } catch {
      continue
    }
    let exit = 'laeuft'
    try {
      exit = JSON.parse(readFileSync(path.join(RUNS, name, 'exit.json'), 'utf8')).exit
    } catch {
      // noch kein Abschluss
    }
    process.stdout.write(`${name}  ${job.board}  slot=${job.slot}  ${job.rolle}  exit=${exit}\n`)
  }
  return 0
}

function main() {
  const w = args(process.argv.slice(2))
  if (w.status || (!w.start && !w.ende)) return status()
  return w.start ? (start(w), 0) : ende(w)
}

try {
  process.exitCode = main()
} catch (fehler) {
  process.stderr.write(`EXTERN: BLOCK ${fehler.message}\n`)
  process.exitCode = 1
}
