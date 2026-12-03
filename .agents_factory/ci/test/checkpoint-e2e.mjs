// Echte CLI-E2E-Pruefung fuer Quittung und Quarantaene. Der komplette Runtime-
// Baum wird in ein temporaeres Root kopiert; Produktions-State bleibt unberuehrt.
import { cpSync, existsSync, mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs'
import { spawnSync } from 'node:child_process'
import { fileURLToPath } from 'node:url'
import os from 'node:os'
import path from 'node:path'

const quelle = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../../..')
const root = mkdtempSync(path.join(os.tmpdir(), 'factory-checkpoint-e2e-'))
const ci = path.join(root, '.agents_factory', 'ci')
let n = 0
const ok = (b, name) => {
  if (!b) throw new Error(`FEHLER: ${name}`)
  n += 1
  console.log(`OK ${n}: ${name}`)
}
const lauf = (argumente) => spawnSync(process.execPath, [path.join(ci, 'pipeline.mjs'), ...argumente], { cwd: root, encoding: 'utf8' })
const schreibe = (relativ, text) => {
  const ziel = path.join(root, relativ)
  mkdirSync(path.dirname(ziel), { recursive: true })
  writeFileSync(ziel, text, 'utf8')
}

try {
  cpSync(path.join(quelle, '.agents_factory', 'ci'), ci, { recursive: true })
  schreibe('AGENTS.md', 'Last run: 77\n')
  schreibe('Status.0', 'STATUS 0\nAusgangszustand.\n')
  // 900: Modellstart-Marker, Distill-Report mit zwei Todos, Quittung.
  const report900 = '# Distill\n\n- [ ] T-001 Quittung schreiben\n- [ ] T-002 Quarantaene belegen\n'
  schreibe('.agents_factory/agent_result/900/result.md', report900)
  schreibe('.agents_factory/agent_result/900/modellstart.json', '{"runId":"checkpoint-e2e"}\n')
  schreibe(
    '.agents_factory/agent_result/900/manifest.json',
    `${JSON.stringify({ run: 900, status: 'running', commit: 'open', jobs: [{ nr: '001', rolle: 'distill', flach: true, status: 'ok', modus: 'llm', runId: null }] }, null, 2)}\n`,
  )
  let r = lauf(['--resume'])
  ok(r.status === 0, 'Quittung: erster Lauf initialisiert den Checkpoint')
  ok(existsSync(path.join(root, 'Status.1')), 'Quittung: Status.1 ist offen')
  r = lauf(['--quittieren', 'T-001,T-002'])
  ok(r.status === 0 && /QUITTIERT=T-001,T-002/.test(r.stdout), 'Quittung: CLI setzt beide IDs')
  ok(!existsSync(path.join(root, 'Status.1')), 'Quittung: Status.1 ist entfernt')
  ok(/Last run: 900/.test(readFileSync(path.join(root, 'AGENTS.md'), 'utf8')), 'Quittung: Last run ist 900')
  ok(readFileSync(path.join(root, 'COMMIT.OK')).length === 0, 'Quittung: COMMIT.OK bleibt leer')

  // 901: offener Checkpoint, Quarantaene.
  schreibe('Status.1', 'Status 1\nHerkunft: checkpoint run 901\n')
  schreibe(
    '.agents_factory/agent_result/901/manifest.json',
    `${JSON.stringify({ run: 901, status: 'running', commit: 'pending', jobs: [], checkpoint: { phase: 'offen', fehlt: ['test'] } }, null, 2)}\n`,
  )
  r = lauf(['--quarantaene', '901', '--grund', 'e2e'])
  ok(r.status === 0, 'Quarantaene: CLI exit 0')
  ok(existsSync(path.join(root, '.agents_factory/agent_result/evidence/901-quarantaene/run')), 'Quarantaene: Run liegt in Evidence')
  ok(existsSync(path.join(root, '.agents_factory/agent_result/evidence/901-quarantaene/quarantaene.json')), 'Quarantaene: Record existiert')
  ok(!existsSync(path.join(root, 'Status.1')), 'Quarantaene: Status.1 ist verschoben')
  ok(!existsSync(path.join(root, 'COMMIT.OK')), 'Quarantaene: COMMIT.OK ist entfernt')

  // 902: Crash nach Run-Move, Record existiert bereits.
  schreibe(
    '.agents_factory/agent_result/evidence/902-quarantaene/quarantaene.json',
    `${JSON.stringify({ run: 902, grund: 'crash', phase: 'run-move', status1Verschoben: false, git: 'gesperrt' }, null, 2)}\n`,
  )
  mkdirSync(path.join(root, '.agents_factory/agent_result/evidence/902-quarantaene/run'), { recursive: true })
  r = lauf(['--quarantaene', '902', '--grund', 'recover'])
  ok(r.status === 0 && /bereits=/.test(r.stdout), 'Quarantaene: Crash-Recovery exit 0')
  const record = JSON.parse(readFileSync(path.join(root, '.agents_factory/agent_result/evidence/902-quarantaene/quarantaene.json'), 'utf8'))
  ok(record.phase === 'done', 'Quarantaene: Recovery markiert done')
  // 903: Crash vor dem Run-Move: Record existiert, Run liegt noch unter agent_result.
  schreibe('Status.1', 'Status 1\nHerkunft: checkpoint run 903\n')
  schreibe(
    '.agents_factory/agent_result/903/manifest.json',
    `${JSON.stringify({ run: 903, status: 'running', commit: 'pending', jobs: [], checkpoint: { phase: 'quarantaene', fehlt: [] } }, null, 2)}\n`,
  )
  schreibe(
    '.agents_factory/agent_result/evidence/903-quarantaene/quarantaene.json',
    `${JSON.stringify({ run: 903, grund: 'crash-vor-move', phase: 'run-move', status1Verschoben: false, git: 'gesperrt' }, null, 2)}\n`,
  )
  r = lauf(['--quarantaene', '903', '--grund', 'vor-move'])
  ok(r.status === 0, 'Quarantaene: Crash vor Run-Move wird fortgesetzt')
  ok(existsSync(path.join(root, '.agents_factory/agent_result/evidence/903-quarantaene/run')), 'Quarantaene: Run nach Vor-Move-Crash in Evidence')
  ok(!existsSync(path.join(root, 'Status.1')), 'Quarantaene: Status.1 nach Vor-Move-Crash verschoben')
  ok(!existsSync(path.join(root, 'COMMIT.OK')), 'Quarantaene: COMMIT.OK nach Vor-Move-Crash entfernt')
  const record903 = JSON.parse(readFileSync(path.join(root, '.agents_factory/agent_result/evidence/903-quarantaene/quarantaene.json'), 'utf8'))
  ok(record903.phase === 'done', 'Quarantaene: Vor-Move-Recovery markiert done')
  console.log(`\nCHECKPOINT E2E PASS: ${n} Pruefungen`)
} finally {
  rmSync(root, { recursive: true, force: true })
}
