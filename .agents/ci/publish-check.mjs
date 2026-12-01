// Veroeffentlicht das Ergebnis eines check-Laufs unter .agents/agent_result/<rolle>/.
import { existsSync } from 'node:fs'
import { mkdir, readdir, readFile, rename, rm, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
const [rolle, id] = process.argv.slice(2)
if (rolle && id) {
  const dir = path.join(ROOT, 'artifacts', 'agents', 'runs', id)
  const lies = async (name) => (existsSync(path.join(dir, name)) ? readFile(path.join(dir, name), 'utf8') : '')
  const log = await lies('run.log')
  let exit = 0
  try {
    exit = JSON.parse(await lies('exit.json')).exit ?? 0
  } catch {
    exit = 0
  }
  const aus = process.env.AGENT_RESULT_DIR ? path.resolve(ROOT, process.env.AGENT_RESULT_DIR) : null
  if (!aus) {
    const laeufe = await readdir(path.join(ROOT, 'artifacts', 'agents', 'runs')).catch(() => [])
    if (laeufe.filter((n) => n.includes(`-${rolle}-`)).sort().at(-1) !== id) process.exit(0)
  }
  const ziel = aus ?? path.join(ROOT, '.agents', 'agent_result', rolle)
  const tmp = `${ziel}.tmp-${id}`
  const schreibZiel = aus ?? tmp
  await mkdir(schreibZiel, { recursive: true })
  await writeFile(
    path.join(schreibZiel, 'ergebnis.md'),
    `# ${rolle} — ${id}\n\nEXIT=${exit}\n\n\`\`\`\n${log.trim()}\n\`\`\`\n`,
    'utf8',
  )
  await writeFile(
    path.join(schreibZiel, 'meta.json'),
    `${JSON.stringify({ rolle, id, modus: 'check', beendet: new Date().toISOString(), exit }, null, 2)}\n`,
    'utf8',
  )
  await writeFile(path.join(schreibZiel, 'run.log'), log, 'utf8')
  const auftrag = await lies('job.json')
  if (auftrag) await writeFile(path.join(schreibZiel, 'auftrag.json'), auftrag, 'utf8')
  if (!aus) {
    await rm(ziel, { recursive: true, force: true })
    await rename(tmp, ziel)
  }
}
