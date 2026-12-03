// Checkpoint-Policy: Wer besitzt Status.1, wann ist ein Modellstart belegt,
// wann darf ein Run finalisieren? Dieses Modul kennt nur den Checkpoint und
// den Run; Persistenz und Pfade kommen als Kontext herein.
import { existsSync, readFileSync } from 'node:fs'
import { readFile } from 'node:fs/promises'
import path from 'node:path'
import { STATUS1, beginneModelllauf, hashTodos, leseStatus, leseTodos, normalisiereTodos } from './checkpoint.mjs'

export function checkpointPolicy({ ROOT, RUNS, jobVerzeichnis, speichere }) {
  const gibtEs = (p) => existsSync(p)

  function status1HerkunftSync() {
    try {
      const treffer = readFileSync(STATUS1, 'utf8').match(/^Herkunft:\s*(.+)$/m)
      return treffer?.[1]?.trim() ?? ''
    } catch {
      return ''
    }
  }

  async function status1Herkunft() {
    return status1HerkunftSync()
  }

  function status1GehoertZuRun(manifest, herkunft) {
    if (!herkunft) return false
    if (herkunft === `checkpoint run ${manifest.run}`) return true
    return (manifest.jobs ?? []).some((job) => job.runId === herkunft)
  }

  // E5: Ein Checkpoint entsteht nur, wenn mindestens ein llm-Job wirklich einen
  // Modellaufruf erreicht hat. Der Marker kommt aus llm.mjs, nicht aus dem Spawn.
  function modellGestartet(run) {
    if (run.manifest.modellGestartet) return true
    // Ein run-eigener Status.1 ist Evidenz, auch wenn der Marker durch einen
    // Absturz zwischen beginneModelllauf() und Marker-Write fehlt.
    if (status1GehoertZuRun(run.manifest, status1HerkunftSync())) return true
    // Nur run-eigene Evidenz zaehlt. Ein globaler Status.1 kann zu einem anderen
    // haengenden Lauf gehoeren und darf diesen Lauf nicht freigeben. Der Marker
    // im Job-/Run-Ordner bleibt auch bei einem Absturz vor job.runId erhalten.
    return run.manifest.jobs.some(
      (job) =>
        job.modus === 'llm' &&
        ((job.runId && gibtEs(path.join(RUNS, job.runId, 'modellstart.json'))) || gibtEs(path.join(jobVerzeichnis(run, job), 'modellstart.json'))),
    )
  }

  // Der Distill-Report ist die einzige Quittung. Ohne vollstaendig abgehakte,
  // unveraenderte TODO-Liste gibt es kein Last run und keine Archivierung.
  async function checkpointPruefen(run) {
    const checkpoint = (run.manifest.checkpoint ??= { phase: 'none', todoHash: null, todos: [], report: null, seit: null, fehlt: [] })
    if (checkpoint.phase === 'quarantaene') return false
    // Ownership vor jedem Early-Return: auch ein bereits geschlossener
    // Checkpoint darf keinen fremden Status.1 freigeben.
    if (leseStatus().status1) {
      const herkunft = await status1Herkunft()
      if (!status1GehoertZuRun(run.manifest, herkunft)) {
        checkpoint.phase = 'offen'
        checkpoint.fehlt = [`Status.1 gehoert zu ${herkunft || 'unbekannter Herkunft'}`]
        await speichere(run)
        return false
      }
    }
    if (checkpoint.phase === 'geschlossen') return true
    if (!modellGestartet(run)) {
      // Ein offener Checkpoint bleibt auch dann eine Sperre, wenn der Marker
      // verloren ging. Er darf nicht durch Finalisierung umgangen werden.
      return checkpoint.phase !== 'offen'
    }
    if (!leseStatus().status1) {
      // Der Marker belegt den echten Start; nur dann darf Status.1 neu entstehen.
      beginneModelllauf(`checkpoint run ${run.nummer}`)
      // Zwischen Pruefung und Anlage kann ein anderer Prozess den Marker gesetzt
      // haben. Dann gilt dessen Herkunft, nicht unsere Annahme.
      const herkunft = await status1Herkunft()
      if (!status1GehoertZuRun(run.manifest, herkunft)) {
        checkpoint.phase = 'offen'
        checkpoint.fehlt = [`Status.1 gehoert zu ${herkunft || 'unbekannter Herkunft'}`]
        await speichere(run)
        return false
      }
    }
    const distill = run.manifest.jobs.find((j) => j.rolle === 'distill')
    if (!distill || distill.status !== 'ok') {
      checkpoint.phase = 'offen'
      checkpoint.fehlt = [distill ? `distill status=${distill.status}` : 'distill fehlt']
      await speichere(run)
      return false
    }
    const reportPfad = path.join(jobVerzeichnis(run, distill), 'result.md')
    const text = gibtEs(reportPfad) ? await readFile(reportPfad, 'utf8') : ''
    const todos = leseTodos(text)
    if (!todos.length) {
      // Ohne Checkliste gibt es nichts zu quittieren: das ist ein Fehlversuch,
      // den `--resume` wie einen gescheiterten Distill erneut startet.
      checkpoint.phase = 'offen'
      checkpoint.fehlt = ['TODO-Liste fehlt im Distill-Report']
      distill.status = 'fehler'
      distill.exit = 95
      await speichere(run)
      return false
    }
    // Ohne Bestand wird aufgenommen, auch wenn ein frueherer Versuch ohne
    // Report nur 'offen' gesetzt hat; sonst bliebe der Lauf fuer immer offen.
    if (!checkpoint.todoHash) {
      checkpoint.phase = 'offen'
      checkpoint.todoHash = hashTodos(todos)
      checkpoint.todos = normalisiereTodos(todos).split('\n')
      checkpoint.report = path.relative(ROOT, reportPfad)
      checkpoint.seit = new Date().toISOString()
      await speichere(run)
      return false
    }
    const fehlt = []
    if (hashTodos(todos) !== checkpoint.todoHash) fehlt.push('TODO-Liste weicht vom Bestand ab')
    const offen = todos.filter((eintrag) => !eintrag.erledigt).map((eintrag) => eintrag.id)
    if (offen.length) fehlt.push(`nicht quittiert: ${offen.join(', ')}`)
    checkpoint.fehlt = fehlt
    if (fehlt.length) {
      await speichere(run)
      return false
    }
    checkpoint.phase = 'geschlossen'
    checkpoint.quittiert = new Date().toISOString()
    await speichere(run)
    return true
  }

  return { status1Herkunft, status1HerkunftSync, status1GehoertZuRun, modellGestartet, checkpointPruefen }
}
