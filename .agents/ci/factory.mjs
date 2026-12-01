// Context Factory: baut je nach Auftrag eine variable Kette und submittet sie.
import { spawnSync } from 'node:child_process'
import { mkdir, rm, writeFile } from 'node:fs/promises'
import { tmpdir } from 'node:os'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
const argv = process.argv.slice(2)
const wert = (name, vorgabe) => (argv.includes(name) ? argv[argv.indexOf(name) + 1] : vorgabe)
const task = wert('--task', '')
const groesse = wert('--size', 'auto')
const stufenArg = Number(wert('--stages', '0'))
const warten = argv.includes('--wait')

if (!task.trim()) {
  console.log('BLOCK: --task "..." fehlt')
  process.exit(2)
}

if (stufenArg && (stufenArg < 2 || stufenArg > 7)) {
  console.log('BLOCK: --stages muss zwischen 2 und 7 liegen')
  process.exit(2)
}
const gross = groesse === 'gross' || (groesse === 'auto' && task.length > 400)
const stufen = stufenArg || (gross ? 7 : 2)

const jobs = []
if (stufen >= 2) {
  jobs.push({ rolle: 'harvest', felder: { auftrag: task } })
  jobs.push({
    rolle: 'reason',
    dependsOn: ['001'],
    felder: { frage: `Aufgabe: ${task}\n\nKontext:\n{{job:001}}` },
  })
}
if (stufen >= 3) {
  jobs.push({
    rolle: 'crosscheck',
    dependsOn: ['002'],
    felder: { auftrag: `Aufgabe: ${task}\n\nKontext:\n{{job:001}}\n\nPlan:\n{{job:002}}` },
  })
}
if (stufen >= 4) {
  jobs.push({
    rolle: 'synthesize',
    dependsOn: ['003'],
    felder: { auftrag: `Aufgabe: ${task}\n\nHarvest:\n{{job:001}}\n\nPlan:\n{{job:002}}\n\nCrosscheck:\n{{job:003}}` },
  })
}
if (stufen >= 5) {
  jobs.push({
    rolle: 'harden',
    dependsOn: ['004'],
    felder: { auftrag: `Aufgabe: ${task}\n\nDossier:\n{{job:004}}` },
  })
}
if (stufen >= 6) {
  jobs.push({
    rolle: 'compress',
    dependsOn: ['005'],
    felder: { auftrag: `Aufgabe: ${task}\n\nPaket:\n{{job:005}}` },
  })
}
if (stufen >= 7) {
  jobs.push({
    rolle: 'publish',
    dependsOn: ['006'],
    felder: { auftrag: `Aufgabe: ${task}\n\nPaket:\n{{job:006}}` },
  })
}

const plan = { name: `factory-${stufen}`, jobs }
const datei = path.join(tmpdir(), `factory-${Date.now()}-${process.pid}.json`)
await mkdir(path.dirname(datei), { recursive: true })
await writeFile(datei, `${JSON.stringify(plan, null, 2)}\n`, 'utf8')

const argumente = [path.join('.agents', 'ci', 'pipeline.mjs'), '--plan', datei]
if (!warten) argumente.push('--detach')
const lauf = spawnSync(process.execPath, argumente, { cwd: ROOT, encoding: 'utf8' })
if (warten) await rm(datei, { force: true })
process.stdout.write(lauf.stdout ?? '')
process.stderr.write(lauf.stderr ?? '')
console.log(`FACTORY_STUFEN=${stufen} PLAN=${path.relative(ROOT, datei)}`)
process.exit(lauf.status ?? 1)
