// Liest die Läufe aus artifacts/agents/runs und zeigt Status, Exit-Code und Protokoll.
import { existsSync } from 'node:fs'
import { readdir, readFile, stat } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

const RUNS = path.join(path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..'), 'artifacts', 'agents', 'runs')
const argv = process.argv.slice(2)
const idArg = argv.includes('--id') ? argv[argv.indexOf('--id') + 1] : null
const tail = argv.includes('--tail') ? Number(argv[argv.indexOf('--tail') + 1]) : 40
const hang = argv.includes('--hang') ? Number(argv[argv.indexOf('--hang') + 1]) : 3600

const statusVon = (exit, alter) => (exit ? (exit.exit === 0 ? 'FERTIG' : 'FEHLER') : alter > hang ? 'HAENGT?' : 'LAEUFT')

process.stdout.on('error', (fehler) => {
  if (fehler.code === 'EPIPE') process.exit(0)
})

async function alterVon(dir) {
  const protokoll = path.join(dir, 'run.log')
  const quelle = existsSync(protokoll) ? protokoll : dir
  return Math.round((Date.now() - (await stat(quelle)).mtimeMs) / 1000)
}

async function lies(pfad, art) {
  try {
    return art === 'json' ? JSON.parse(await readFile(pfad, 'utf8')) : await readFile(pfad, 'utf8')
  } catch {
    return null
  }
}

async function zeige(id) {
  const dir = path.join(RUNS, id)
  if (!existsSync(dir)) {
    console.log(`BLOCK: unbekannter Lauf: ${id}`)
    return 2
  }
  const meta = await lies(path.join(dir, 'meta.json'), 'json')
  const exit = await lies(path.join(dir, 'exit.json'), 'json')
  const log = (await lies(path.join(dir, 'run.log'))) ?? '(kein Protokoll)'
  const zeilen = log.split('\n')
  console.log(`RUN=${id}`)
  console.log(`ROLLE=${meta?.rolle ?? '?'} MODUS=${meta?.modus ?? '?'} GESTARTET=${meta?.gestartet ?? '?'}`)
  const alter = await alterVon(dir)
  console.log(`STATUS=${statusVon(exit, alter)} EXIT=${exit?.exit ?? '-'} ALTER=${alter}s`)
  console.log(`--- Protokoll, letzte ${tail} Zeilen ---`)
  console.log(zeilen.slice(-tail).join('\n'))
  return exit && exit.exit !== 0 ? 1 : 0
}

async function liste() {
  if (!existsSync(RUNS)) {
    console.log('keine Läufe: artifacts/agents/runs fehlt')
    return 0
  }
  const ids = (await readdir(RUNS)).sort().reverse()
  if (!ids.length) {
    console.log('keine Läufe')
    return 0
  }
  console.log('| Lauf | Rolle | Modus | Status | Exit | Alter |')
  console.log('|---|---|---|---|---:|---:|')
  for (const id of ids) {
    const dir = path.join(RUNS, id)
    const meta = await lies(path.join(dir, 'meta.json'), 'json')
    const exit = await lies(path.join(dir, 'exit.json'), 'json')
    const alter = await alterVon(dir)
    const status = statusVon(exit, alter)
    console.log(`| ${id} | ${meta?.rolle ?? '?'} | ${meta?.modus ?? '?'} | ${status} | ${exit?.exit ?? '-'} | ${alter}s |`)
  }
  return 0
}

process.exitCode = idArg ? await zeige(idArg) : await liste()
