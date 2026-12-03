// CLI: Argumente lesen, Plan einreichen, Modus wählen. Die Composition
// (pipeline.mjs) reicht die Handler hinein; hier liegt keine Job- oder
// Scheduler-Logik.
import { spawn } from 'node:child_process'
import { existsSync, openSync } from 'node:fs'
import { mkdir, readFile, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { stamp } from './util.mjs'

export async function daemonAktiv(LOCK, pidLebt) {
  try {
    const { pid } = JSON.parse(await readFile(path.join(LOCK, 'pid.json'), 'utf8'))
    return pidLebt(pid)
  } catch {
    return false
  }
}

export function parseArgs(argv) {
  const wert = (name, vorgabe) => (argv.includes(name) ? argv[argv.indexOf(name) + 1] : vorgabe)
  const flagge = (name) => argv.includes(name)
  return {
    planPfad: wert('--plan', ''),
    submitPfad: wert('--submit', ''),
    zyklusAufgabe: wert('--zyklus', ''),
    kleinProfil: flagge('--klein'),
    fortsetzen: flagge('--resume'),
    quittierenIds: wert('--quittieren', ''),
    quarantaeneRun: wert('--quarantaene', ''),
    quarantaeneGrund: wert('--grund', 'manuelle Quarantaene'),
    nurStatus: flagge('--status'),
    nurReview: flagge('--review'),
    daemonModus: flagge('--daemon'),
  }
}

export async function runCli({
  opt, ROOT, INBOX, LOG, LOCK, entry, planFehler, zyklusPlan,
  quittieren, quarantaene, reviewsAbarbeiten, status, daemon, pidLebt,
}) {
  const zufall = () => Math.random().toString(36).slice(2, 8)
  const gibtEs = (p) => existsSync(p)

  const brunning = () => daemonAktiv(LOCK, pidLebt)

  // Ein Daemon-Start, eine Stelle: detached, geloggt, unref. Beide
  // Aufrufstellen (erster Start und Re-Check) benutzen ihn.
  function starteDaemon() {
    const fd = openSync(LOG, 'a')
    const kind = spawn(process.execPath, [entry, '--daemon'], {
      cwd: ROOT,
      detached: true,
      stdio: ['ignore', fd, fd],
      windowsHide: true,
    })
    kind.unref()
    return kind
  }

  async function sendePlan(plan) {
    if (!Array.isArray(plan.jobs) || !plan.jobs.length) {
      console.log('BLOCK: Plan ohne jobs')
      return 2
    }
    const grund = planFehler(plan)
    if (grund) {
      console.log(`BLOCK: ${grund}`)
      return 2
    }
    await mkdir(INBOX, { recursive: true })
    const id = `${stamp()}-${zufall()}`
    const anfrage = path.join(INBOX, `${id}.json`)
    await writeFile(anfrage, `${JSON.stringify({ id, name: plan.name ?? id, jobs: plan.jobs }, null, 2)}\n`, 'utf8')
    const laeuft = await brunning()
    if (!laeuft) {
      const kind = starteDaemon()
      console.log(`REQUEST=${id}`)
      console.log(`DAEMON=${kind.pid}`)
      console.log(`LOG=${path.relative(ROOT, LOG)}`)
    } else {
      console.log(`REQUEST=${id}`)
      console.log('DAEMON=laeuft')
      if (!(await brunning()) && gibtEs(anfrage)) starteDaemon()
    }
    return 0
  }

  async function submit(datei) {
    await mkdir(path.dirname(LOG), { recursive: true })
    const plan = JSON.parse(await readFile(path.resolve(ROOT, datei), 'utf8'))
    return sendePlan(plan)
  }

  if (opt.quittierenIds) return quittieren(opt.quittierenIds.split(',').map((id) => id.trim()).filter(Boolean))
  if (opt.quarantaeneRun) return quarantaene(opt.quarantaeneRun, opt.quarantaeneGrund)
  if (opt.nurReview) return reviewsAbarbeiten()
  if (opt.nurStatus) return status()
  if (opt.submitPfad || opt.planPfad) return submit(opt.submitPfad || opt.planPfad)
  if (opt.zyklusAufgabe) return sendePlan(zyklusPlan(opt.zyklusAufgabe, opt.kleinProfil, zufall()))
  if (opt.fortsetzen || opt.daemonModus) return daemon()
  console.log('BLOCK: --submit <plan>, --plan <plan>, --zyklus "<Aufgabe>" [--klein], --resume, --daemon, --review, --status, --quittieren T-001,T-002 oder --quarantaene <run>')
  return 2
}
