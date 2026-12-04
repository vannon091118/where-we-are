// Scheduler: Worker bis AGENT_MAX_WORKERS, Slot B nur fuer Review, deterministischer
// Nachlauf und Destillation. Die Job-Ausfuehrung selbst kommt als Callback.
import { appendFile, mkdir, writeFile } from 'node:fs/promises'
import pathModule from 'node:path'

export function scheduler({
  MAX_WORKER, MAX_JOBS, LOG,
  lockGehoertMir, speichere, reviewVorhanden, arbeite,
  flachZuJobs, distillJob, sammleReviewPfade, seitenlauf,
  naechsteNebenarbeit, fehlerSatz, jobVerzeichnis, freieLeases, pathFn = pathModule.join,
}) {
  async function distillAnhaengen(run) {
    const jobs = run.manifest.jobs
    if (!jobs.length || jobs.length >= MAX_JOBS) return false
    if (!jobs.some((j) => j.modus === 'llm')) return false
    if (jobs.some((j) => j.rolle === 'distill')) return false
    if (jobs.some((j) => j.status === 'offen' || j.status === 'laufend' || j.status === 'WAITING_FOR_EVENT')) return false
    if (jobs.length === 1 && jobs[0].flach) {
      const fehler = await flachZuJobs(run, jobs[0])
      if (fehler) throw new Error(fehler)
    }
    run.manifest.jobs.push(distillJob(run.nummer, jobs))
    await speichere(run)
    return true
  }

  async function versucheDistill(run) {
    try {
      return await distillAnhaengen(run)
    } catch (fehler) {
      run.manifest.distillFehler = fehler.message
      await appendFile(LOG, `${new Date().toISOString()} DISTILL_FEHLER ${fehler.message}\n`).catch(() => {})
      await speichere(run).catch(() => {})
      return false
    }
  }

  async function nebenbahn(run, artVorgabe = null) {
    const ordner = pathFn(run.pfad, 'nebenbahn')
    await mkdir(ordner, { recursive: true })
    const art = artVorgabe ?? run.manifest.nebenbahn?.art ?? naechsteNebenarbeit(run)
    const berichte = {}
    const ausfuehren = async (name, programm, argumente) => {
      const lauf = await seitenlauf(programm, argumente)
      await writeFile(pathFn(ordner, `${name}.stdout.log`), lauf.stdout, 'utf8').catch(() => {})
      await writeFile(pathFn(ordner, `${name}.stderr.log`), lauf.stderr, 'utf8').catch(() => {})
      return lauf
    }
    const reviews = []
    if (art === 'review') {
      const pfade = sammleReviewPfade()
      if (pfade.length) {
        const lauf = await ausfuehren('review-batch', 'review.mjs', pfade)
        reviews.push({ datei: `${pfade.length} Anfragen`, exit: lauf.exit, stdout: lauf.stdout.trim().slice(0, 500) })
      }
      berichte.verzeichnis = 'nebenbahn'
    } else if (art === 'hygiene') {
      const lauf = await ausfuehren('hygiene', 'hygiene.mjs', [run.pfad])
      berichte.hygiene = 'nebenbahn/hygiene.md'
      berichte.hygieneExit = lauf.exit
    } else {
      const lauf = await ausfuehren('fallback', 'hygiene.mjs', [run.pfad, 'fallback'])
      berichte.fallback = 'nebenbahn/fallback.md'
      berichte.fallbackExit = lauf.exit
    }
    return { art, reviews, ...berichte }
  }

  async function prozess(run) {
    const aktiv = new Set()
    // Der Lock-Check in arbeite() ist asynchron; ohne dieses synchrone Set
    // koennte der naechste Loop-Durchlauf denselben Job ein zweites Mal
    // starten, bevor er sich als 'laufend' markiert hat.
    const gestartet = new Set()
    for (;;) {
      if (!(await lockGehoertMir())) return
      await versucheDistill(run)
      if (aktiv.size < MAX_WORKER && !run.manifest.nebenbahn?.erledigt && reviewVorhanden()) {
        run.manifest.nebenbahn = { art: 'review', gestartet: new Date().toISOString(), erledigt: false }
        await appendFile(LOG, `${new Date().toISOString()} SLOT_B run=${run.nummer} art=review\n`).catch(() => {})
        await speichere(run).catch(() => {})
        const seite = nebenbahn(run)
          .then((stand) => {
            run.manifest.nebenbahn = { ...run.manifest.nebenbahn, ...stand, erledigt: true }
          })
          .catch((fehler) => {
            run.manifest.nebenbahn = { ...run.manifest.nebenbahn, fehler: fehler.message, erledigt: true }
          })
          .finally(() => {
            aktiv.delete(seite)
            speichere(run).catch(() => {})
          })
        aktiv.add(seite)
      }
      for (const job of run.manifest.jobs.filter((j) => j.status === 'offen')) {
        if (aktiv.size >= MAX_WORKER) break
        const abhaengig = (job.dependsOn ?? []).map((nr) => run.manifest.jobs.find((j) => j.nr === nr))
        const unaufloesbar = (job.dependsOn ?? []).some((nr) => !run.manifest.jobs.find((j) => j.nr === nr))
        if (unaufloesbar || abhaengig.some((j) => j?.status === 'fehler')) {
          job.status = 'fehler'
          const exit = unaufloesbar ? 97 : 98
          await fehlerSatz(jobVerzeichnis(run, job), job, null, `ABHAENGIGKEIT FEHLER\nexit=${exit}\n`, exit).catch(async (schreibfehler) => {
            await appendFile(LOG, `${new Date().toISOString()} FEHLERSATZ_FEHLER ${job.nr}: ${schreibfehler.message}\n`).catch(() => {})
          })
          await speichere(run)
          continue
        }
        if (abhaengig.some((j) => j?.status !== 'ok')) continue
        if (gestartet.has(job.nr)) continue
        gestartet.add(job.nr)
        const lauf = arbeite(run, job).finally(() => {
          aktiv.delete(lauf)
          gestartet.delete(job.nr)
        })
        aktiv.add(lauf)
      }
      if (aktiv.size) {
        await Promise.race([...aktiv])
        continue
      }
      // Ab hier ist kein Worker aktiv; die folgenden Guards brauchen kein
      // zweites !aktiv.size.
      const wartend = run.manifest.jobs.filter((j) => j.status === 'WAITING_FOR_EVENT')
      if (wartend.length && (await freieLeases()) > 0) {
        for (const job of wartend) {
          job.status = 'offen'
          delete job.wartetAuf
        }
        await speichere(run)
        continue
      }
      if (wartend.length) {
        for (const job of wartend) {
          job.status = 'fehler'
          job.exit = 97
          await fehlerSatz(jobVerzeichnis(run, job), job, null, 'KEINE FREIE LEASE\nexit=97\n', 97).catch(() => {})
        }
        await speichere(run)
        continue
      }
      const verwaist = run.manifest.jobs.filter((j) => j.status === 'laufend')
      if (verwaist.length) {
        for (const job of verwaist) {
          job.status = 'fehler'
          await fehlerSatz(jobVerzeichnis(run, job), job, null, 'VERWAISTER JOB\nexit=97\n', 97).catch(() => {})
        }
        await speichere(run)
        continue
      }
      if (!run.manifest.jobs.some((j) => j.status === 'offen' || j.status === 'laufend' || j.status === 'WAITING_FOR_EVENT')) {
        if (!run.manifest.nachlauf?.erledigt) {
          const art = naechsteNebenarbeit({ reviewVorhanden: false })
          run.manifest.nachlauf = { art, gestartet: new Date().toISOString(), erledigt: false }
          await speichere(run).catch(() => {})
          try {
            const stand = await nebenbahn(run, art)
            run.manifest.nachlauf = { ...run.manifest.nachlauf, ...stand, erledigt: true }
          } catch (fehler) {
            run.manifest.nachlauf = { ...run.manifest.nachlauf, fehler: fehler.message, erledigt: true }
          }
          await speichere(run).catch(() => {})
        }
        if (await versucheDistill(run)) continue
        break
      }
      if (!run.manifest.jobs.some((j) => j.status === 'laufend')) {
        const blockiert = run.manifest.jobs.filter((j) => j.status === 'offen')
        if (blockiert.length) {
          for (const job of blockiert) {
            job.status = 'WAITING_FOR_EVENT'
            job.wartetAuf = 'lease'
            job.seit = new Date().toISOString()
          }
          await speichere(run)
          if (await versucheDistill(run)) continue
          break
        }
      }
    }
    await Promise.allSettled([...aktiv])
  }

  return { prozess }
}
