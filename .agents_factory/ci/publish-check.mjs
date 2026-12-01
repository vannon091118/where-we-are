// Veroeffentlicht das Ergebnis eines check-Laufs unter AGENT_RESULT_DIR.
import { existsSync } from 'node:fs'
import { mkdir, readFile, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { pfadImBaum } from './env.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
const [rolle, id, codeArg] = process.argv.slice(2)
if (!process.env.AGENT_RESULT_DIR) {
  console.error('BLOCK: AGENT_RESULT_DIR fehlt; check-Laeufe muessen von der Runtime gestartet werden.')
  process.exit(2)
}
if (rolle && id) {
  const dir = path.join(ROOT, 'artifacts', 'agents', 'runs', id)
  const lies = async (name) => (existsSync(path.join(dir, name)) ? readFile(path.join(dir, name), 'utf8') : '')
  const log = await lies('run.log')
  let exit = codeArg === undefined ? 0 : Number(codeArg)
  if (!Number.isInteger(exit)) exit = 0
  if (codeArg === undefined) {
    try {
      exit = JSON.parse(await lies('exit.json')).exit ?? 0
    } catch {
      exit = 0
    }
  }
  const ziel = pfadImBaum(process.env.AGENT_RESULT_DIR)
  let job = {}
  let start = null
  try {
    job = JSON.parse(await readFile(path.join(ziel, 'job.json'), 'utf8'))
  } catch {
    job = {}
  }
  try {
    start = JSON.parse(await lies('meta.json')).gestartet ?? null
  } catch {
    start = null
  }
  const contractStatus = exit === 0 ? 'complete' : 'blocked'
  const contract = {
    path: '.agents_factory/contracts/output.json',
    version: 1,
    ok: exit === 0,
    status: contractStatus,
    grund: exit === 0 ? '' : `Check-Exit ${exit}`,
  }
  const contractBlock = {
    role: rolle,
    status: contractStatus,
    summary: `Check-Befehl beendet mit Exit ${exit}.`,
    evidence: [{ path: 'run.log', note: 'Vollstaendiges Kommando-Protokoll' }],
  }
  await mkdir(ziel, { recursive: true })
  await writeFile(
    path.join(ziel, 'result.md'),
    `# ${rolle} — ${id}\n\nEXIT=${exit}\n\n\`\`\`\n${log.trim()}\n\`\`\`\n\nCONTRACT:\n\`\`\`json\n${JSON.stringify(contractBlock, null, 2)}\n\`\`\`\n`,
    'utf8',
  )
  await writeFile(
    path.join(ziel, 'meta.json'),
    `${JSON.stringify({ rolle, id, modus: 'check', skills: job.skills ?? [], freigaben: job.freigaben ?? [], contract, herkunft: job.herkunft ?? null, kette: job.kette ?? [], gestartet: start, beendet: new Date().toISOString(), exit }, null, 2)}\n`,
    'utf8',
  )
  await writeFile(path.join(ziel, 'run.log'), log, 'utf8')
}
