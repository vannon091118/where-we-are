// Finalisierung, Inbox-Lifecycle und Daemon-Schleife. Die Komposition reicht
// Scheduler, Run-Store und Checkpoint-Callbacks hinein; dieses Modul kennt
// weder CLI-Argumente noch Job-Ausführung im Detail.
import { appendFile, mkdir, readFile, readdir, rename, rm, writeFile } from 'node:fs/promises'
import path from 'node:path'

export function finalizer({
  LOG, INBOX, speichere, lastRun, setLastRun, gibFrei,
  checkpointPruefen, modellGestartet, requestLoeschen, requestSetzen,
  prozess, neuenRun, archiviere, archiviereAbgeschlossene, neuesterOffener,
  sperre, freigeben, beende, raeumeLeases, leseStatus, fortsetzen,
}) {
  async function finalisiere(run) {
    const terminal = run.manifest.jobs.every((j) => j.status === 'ok' || j.status === 'fehler')
    if (!terminal) return false
    const modell = modellGestartet(run)
    const checkpointOffen = run.manifest.checkpoint?.phase === 'offen'
    if ((modell || checkpointOffen) && !(await checkpointPruefen(run))) return false
    const fehler = run.manifest.jobs.some((j) => j.status !== 'ok')
    if (run.manifest.nebenbahn && !run.manifest.nebenbahn.ergebnis) {
      const bericht = path.join(run.pfad, 'nebenbahn', 'ergebnis.json')
      await mkdir(path.dirname(bericht), { recursive: true }).catch(() => {})
      await writeFile(bericht, `${JSON.stringify({ request: run.manifest.request ?? null, ...run.manifest.nebenbahn }, null, 2)}\n`, 'utf8').catch(() => {})
      run.manifest.nebenbahn.ergebnis = 'nebenbahn/ergebnis.json'
    }
    run.manifest.status = fehler || run.manifest.distillFehler ? 'completed_with_errors' : 'success'
    run.manifest.beendet = new Date().toISOString()
    if (run.manifest.commit !== 'done') {
      run.manifest.commit = 'pending'
      await speichere(run)
      const alt = await lastRun()
      if (alt < run.nummer) await setLastRun(run.nummer)
      run.manifest.commit = 'done'
      await speichere(run)
    }
    requestLoeschen()
    if (modell) gibFrei()
    run.abgeschlossen = true
    return true
  }

  async function naechsteAnfrage() {
    await mkdir(INBOX, { recursive: true })
    const dateien = (await readdir(INBOX)).filter((n) => n.endsWith('.json')).sort()
    if (!dateien.length) return null
    const datei = path.join(INBOX, dateien[0])
    const anfrage = JSON.parse(await readFile(datei, 'utf8'))
    return { datei, anfrage }
  }

  async function anfrageStarten(run, datei) {
    const roh = JSON.parse(await readFile(datei, 'utf8'))
    const name = String(roh.name ?? roh.request ?? roh.titel ?? path.basename(datei, '.json'))
    requestSetzen(name, 'pipeline')
    run.manifest.request = name
    const sauber = {
      ...roh,
      jobs: (roh.jobs ?? []).map((j) => ({ ...j, env: Object.fromEntries(Object.keys(j.env ?? {}).map((k) => [k, '***'])) })),
    }
    await writeFile(path.join(run.pfad, 'request.json'), `${JSON.stringify(sauber, null, 2)}\n`, 'utf8')
    await rm(datei, { force: true })
  }

  async function daemon() {
    if (!(await sperre())) {
      console.log('RUNTIME_LAEUFT')
      return 0
    }
    try {
      await mkdir(path.dirname(LOG), { recursive: true })
      const stand = leseStatus()
      await appendFile(
        LOG,
        `${new Date().toISOString()} CHECKPOINT STATUS0=${stand.status0 ? 'da' : 'fehlt'} STATUS1=${stand.status1 ? 'da' : 'fehlt'} COMMIT_OK=${stand.commitOk.vorhanden ? (stand.commitOk.leer ? 'leer' : 'ungueltig') : 'fehlt'}\n`,
      ).catch(() => {})
      await raeumeLeases()
      await archiviereAbgeschlossene()
      let offen = await neuesterOffener()
      if (offen?.manifest.commit === 'pending') {
        const geschlossen = !offen.manifest.checkpoint || offen.manifest.checkpoint.phase === 'geschlossen'
        if (!geschlossen) {
          await appendFile(LOG, `${new Date().toISOString()} CHECKPOINT_OFFEN run=${offen.nummer} commit=pending\n`).catch(() => {})
        } else {
          const alt = await lastRun()
          if (alt < offen.nummer) await setLastRun(offen.nummer)
          offen.manifest.commit = 'done'
          offen.abgeschlossen = false
          await speichere(offen)
          offen = null
        }
      }
      if (offen) {
        for (const job of offen.manifest.jobs) {
          if (job.status !== 'laufend') continue
          await beende(job.runId)
          job.status = 'offen'
        }
        const distill = offen.manifest.jobs.find((job) => job.rolle === 'distill')
        if (fortsetzen && distill && distill.status === 'fehler') {
          distill.status = 'offen'
          distill.exit = null
          distill.runId = null
        }
        offen.manifest.status = 'running'
        await speichere(offen)
      }
      while (true) {
        if (offen) {
          await prozess(offen)
          if (await finalisiere(offen)) {
            await archiviere(offen)
          } else {
            await appendFile(
              LOG,
              `${new Date().toISOString()} CHECKPOINT_OFFEN run=${offen.nummer} ${(offen.manifest.checkpoint?.fehlt ?? []).join('; ')}\n`,
            ).catch(() => {})
            return 0
          }
          offen = null
          continue
        }
        const naechste = await naechsteAnfrage()
        if (!naechste) break
        let run
        try {
          run = await neuenRun(naechste.anfrage, path.basename(naechste.datei, '.json'))
        } catch (fehler) {
          await rename(naechste.datei, `${naechste.datei}.fehler`).catch(() => {})
          console.log(`BLOCK: Auftrag verworfen (${fehler.message})`)
          continue
        }
        await anfrageStarten(run, naechste.datei)
        await prozess(run)
        if (await finalisiere(run)) await archiviere(run)
      }
      return 0
    } finally {
      await freigeben()
    }
  }

  return { finalisiere, naechsteAnfrage, anfrageStarten, daemon }
}
