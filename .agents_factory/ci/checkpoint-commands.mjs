// Die beiden root-state-veraendernden Checkpoint-Kommandos. Sie bekommen die
// Pipeline-Abhaengigkeiten als Kontext, damit dieses Modul keinen Run-Ordner
// und keinen Daemon selbst aufbaut.
import { existsSync } from 'node:fs'
import { appendFile, cp, mkdir, readFile, rm } from 'node:fs/promises'
import path from 'node:path'
import { benenneUm, schreibeAtomar } from './util.mjs'
import { entferneFreigabe, hashTodos, leseStatus, leseTodos, setzeQuittung, verschiebeStatus1 } from './checkpoint.mjs'

export function checkpointCommands({
  ROOT,
  RES,
  RUNS,
  LOG,
  neuesterOffener,
  finalisiere,
  checkpointPruefen,
  status1Herkunft,
  status1GehoertZuRun,
  brunning,
  sperre,
  freigeben,
  pidLebt,
  requestLoeschen,
}) {
  const gibtEs = (p) => existsSync(p)

  // E6/P2: Quittung als Kommando. Der Report bleibt Text, der Hash bleibt gleich;
  // gesetzt werden nur explizit genannte, vorhandene TODO-IDs.
  async function quittieren(ids) {
    const offen = await neuesterOffener()
    if (!offen) {
      console.log('BLOCK: kein offener Lauf')
      return 2
    }
    const checkpoint = offen.manifest.checkpoint
    const distill = offen.manifest.jobs.find((job) => job.rolle === 'distill')
    if (!checkpoint?.report || !distill) {
      console.log('BLOCK: offener Lauf hat keinen Distill-Report')
      return 2
    }
    const report = path.resolve(ROOT, checkpoint.report)
    if (!gibtEs(report)) {
      console.log(`BLOCK: Report fehlt: ${checkpoint.report}`)
      return 2
    }
    const text = await readFile(report, 'utf8')
    const ergebnis = setzeQuittung(text, ids)
    if (!ergebnis.ok) {
      console.log(`BLOCK: ${ergebnis.grund}`)
      return 2
    }
    const vorher = hashTodos(leseTodos(text))
    const nachher = hashTodos(leseTodos(ergebnis.text))
    if (vorher !== nachher || (checkpoint.todoHash && vorher !== checkpoint.todoHash)) {
      console.log('BLOCK: Report-Hash weicht vom Checkpoint-Bestand ab')
      return 2
    }
    await schreibeAtomar(report, ergebnis.text)
    if (!(await checkpointPruefen(offen))) {
      console.log(`BLOCK: Quittung unvollstaendig: ${(offen.manifest.checkpoint?.fehlt ?? []).join('; ')}`)
      return 2
    }
    if (!(await finalisiere(offen))) {
      console.log('BLOCK: Lauf ist nach der Quittung nicht terminal')
      return 2
    }
    console.log(`QUITTIERT=${ergebnis.ids.join(',')} RUN=${offen.nummer}`)
    return 0
  }

  // P2: Quarantaene beendet den Haenger, ohne Git freizugeben. Status.1 und die
  // Laufdaten wandern nach agent_result/evidence; COMMIT.OK wird entfernt.
  async function quarantaene(runNummer, grund) {
    const nummer = String(runNummer ?? '').trim()
    if (!/^\d+$/.test(nummer)) {
      console.log('BLOCK: --quarantaene braucht eine Run-Nummer')
      return 2
    }
    const runPfad = path.join(RES, nummer)
    const ziel = path.join(RES, 'evidence', `${nummer}-quarantaene`)
    const zielRun = path.join(ziel, 'run')
    if (!gibtEs(runPfad)) {
      // Ein Crash nach dem Run-Move darf den Lauf nicht unsichtbar machen. Der
      // Evidence-Record wird vor dem Move geschrieben; ein zweiter Aufruf
      // erkennt den abgeschlossenen bzw. halbfertigen Move.
      if (gibtEs(path.join(ziel, 'quarantaene.json')) && gibtEs(zielRun)) {
        const recordPfad = path.join(ziel, 'quarantaene.json')
        try {
          const record = JSON.parse(await readFile(recordPfad, 'utf8'))
          record.phase = 'done'
          record.status1Verschoben = gibtEs(path.join(ziel, 'Status.1'))
          record.zeit = new Date().toISOString()
          await schreibeAtomar(recordPfad, `${JSON.stringify(record, null, 2)}\n`)
        } catch {
          // Der vorhandene Record bleibt als Beleg stehen.
        }
        await appendFile(LOG, `${new Date().toISOString()} QUARANTAENE run=${nummer} bereits=${path.relative(ROOT, ziel)} git=gesperrt\n`).catch(() => {})
        requestLoeschen()
        console.log(`QUARANTAENE run=${nummer} bereits=${path.relative(ROOT, ziel)} git=gesperrt`)
        return 0
      }
      console.log(`BLOCK: Run ${nummer} nicht in ${path.relative(ROOT, RES)}`)
      return 2
    }
    const manifestPfad = path.join(runPfad, 'manifest.json')
    let manifest = null
    if (gibtEs(manifestPfad)) {
      manifest = JSON.parse(await readFile(manifestPfad, 'utf8'))
    }
    if (!manifest) {
      console.log(`BLOCK: Run ${nummer} hat kein Manifest`)
      return 2
    }
    // Ein Abbruch nach dem Manifest-Write ist wiederholbar: der Run steht dann
    // bereits auf quarantined, liegt aber noch unter agent_result/<nr>. Der
    // naechste Aufruf vollendet den Move statt fuer immer zu blockieren.
    const bereitsQuarantaene = manifest.checkpoint?.phase === 'quarantaene'
    if (!bereitsQuarantaene && !(manifest.status === 'running' || manifest.commit === 'pending')) {
      console.log(`BLOCK: Run ${nummer} ist nicht offen (status=${manifest.status}, commit=${manifest.commit})`)
      return 2
    }
    if (!bereitsQuarantaene && manifest.checkpoint?.phase !== 'offen') {
      console.log(`BLOCK: Run ${nummer} hat keinen offenen Checkpoint (phase=${manifest.checkpoint?.phase ?? 'keins'})`)
      return 2
    }
    if (await brunning()) {
      console.log('BLOCK: Daemon laeuft; Quarantaene braucht einen gestoppten Lauf')
      return 2
    }
    if (leseStatus().status1) {
      const herkunft = await status1Herkunft()
      if (!status1GehoertZuRun(manifest, herkunft)) {
        console.log(`BLOCK: Status.1 gehoert zu ${herkunft || 'unbekannter Herkunft'}, nicht zu Run ${nummer}`)
        return 2
      }
    }
    for (const job of manifest.jobs ?? []) {
      if (job.status !== 'laufend' || !job.runId) continue
      const pidDatei = path.join(RUNS, job.runId, 'pid.json')
      if (!gibtEs(pidDatei)) continue
      try {
        const pid = JSON.parse(await readFile(pidDatei, 'utf8')).pid
        if (pidLebt(pid)) {
          console.log(`BLOCK: Job ${job.nr} lebt noch (pid=${pid}); erst beenden`)
          return 2
        }
      } catch {
        // Unlesbare PID ist kein lebender Job.
      }
    }
    if (!(await sperre())) {
      console.log('BLOCK: Runtime-Lock ist belegt; Quarantaene nicht konkurrierend ausfuehren')
      return 2
    }
    try {
      return await quarantaeneMitLock(nummer, grund, runPfad, manifestPfad, manifest, ziel)
    } finally {
      await freigeben()
    }
  }

  async function quarantaeneMitLock(nummer, grund, runPfad, manifestPfad, manifest, ziel) {
    await mkdir(ziel, { recursive: true })
    const recordPfad = path.join(ziel, 'quarantaene.json')
    await schreibeAtomar(
      recordPfad,
      `${JSON.stringify({ run: Number(nummer), grund, zeit: new Date().toISOString(), entscheider: 'cli', phase: 'run-move', status1Verschoben: false, git: 'gesperrt' }, null, 2)}\n`,
    )
    const statusZiel = path.join(ziel, 'Status.1')
    const status1Verschoben = await verschiebeStatus1(statusZiel)
    // Auch ohne Status.1 bleibt Git gesperrt: keine Freigabe fuer einen Haenger.
    entferneFreigabe()
    manifest.status = 'quarantined'
    manifest.commit = 'blocked'
    manifest.beendet = new Date().toISOString()
    manifest.checkpoint = {
      ...(manifest.checkpoint ?? {}),
      phase: 'quarantaene',
      quarantaene: { grund, zeit: new Date().toISOString(), entscheider: 'cli' },
    }
    await schreibeAtomar(manifestPfad, `${JSON.stringify(manifest, null, 2)}\n`)
    const runZiel = path.join(ziel, 'run')
    try {
      await benenneUm(runPfad, runZiel)
    } catch {
      await cp(runPfad, runZiel, { recursive: true, force: true })
      await rm(runPfad, { recursive: true, force: true })
    }
    await schreibeAtomar(
      recordPfad,
      `${JSON.stringify({ run: Number(nummer), grund, zeit: new Date().toISOString(), entscheider: 'cli', phase: 'done', status1Verschoben: status1Verschoben || gibtEs(path.join(ziel, 'Status.1')), git: 'gesperrt' }, null, 2)}\n`,
    )
    await appendFile(LOG, `${new Date().toISOString()} QUARANTAENE run=${nummer} grund=${grund} status1=${status1Verschoben ? 'verschoben' : 'fehlte'} git=gesperrt\n`).catch(() => {})
    requestLoeschen()
    console.log(`QUARANTAENE run=${nummer} evidenz=${path.relative(ROOT, ziel)} git=gesperrt`)
    return 0
  }

  return { quittieren, quarantaene }
}
