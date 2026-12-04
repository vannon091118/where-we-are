// Persistenz und Lebenszyklus eines Laufs: Manifest, Runtime-Lock, Last run,
// Archivierung. Reine Datei-/Prozessarbeit; keine Modell- oder Joblogik.
import { randomUUID } from 'node:crypto'
import { existsSync } from 'node:fs'
import { appendFile, cp, mkdir, readFile, readdir, rm, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { benenneUm, schreibeAtomar } from './util.mjs'

// Eine Form fuer job.json: der Lauf schreibt sie vor dem Start, der Fehlerfall
// im Run-Store. Der Korrekturhinweis ist ein Text, kein Boolean; ein
// job.korrektur === true ohne Hinweis wird nicht als "true" in den Prompt
// geschrieben.
export function jobAnfrage(job, { felder = job.felder ?? {}, kontext = job.kontext ?? '', kontextQuelle = job.kontextQuelle ?? '', contract = job.contract ?? null } = {}) {
  const hinweis = job.korrekturHinweis ?? (typeof job.korrektur === 'string' ? job.korrektur : '')
  return {
    rolle: job.rolle,
    modus: job.modus,
    felder,
    kontext,
    kontextQuelle,
    herkunft: job.herkunft ?? null,
    dependsOn: job.dependsOn ?? [],
    kette: job.kette ?? [],
    flach: Boolean(job.flach),
    freigaben: job.freigaben ?? [],
    korrektur: hinweis,
    skills: job.skills ?? [],
    contract: contract ?? { path: '.agents_factory/contracts/output.json', version: 1 },
  }
}

export async function schreibeExit(ziel, { exit, runId = null, contract = null }) {
  await mkdir(ziel, { recursive: true })
  await schreibeAtomar(path.join(ziel, 'exit.json'), `${JSON.stringify({ exit, runId, contract }, null, 2)}\n`)
}

export async function schreibeMeta(ziel, job, { runId = null, exit = undefined, beendet = false } = {}) {
  const datei = path.join(ziel, 'meta.json')
  let alt = {}
  try {
    alt = JSON.parse(await readFile(datei, 'utf8'))
  } catch {
    alt = {}
  }
  const jetzt = new Date().toISOString()
  const meta = {
    ...alt,
    rolle: job.rolle,
    id: alt.id ?? runId ?? null,
    modus: job.modus,
    skills: job.skills ?? [],
    freigaben: job.freigaben ?? [],
    contract: job.contract ?? alt.contract ?? null,
    herkunft: job.herkunft ?? alt.herkunft ?? null,
    kette: job.kette ?? alt.kette ?? [],
    gestartet: alt.gestartet ?? jetzt,
    versuche: job.contract?.versuche ?? alt.versuche,
  }
  if (beendet) meta.beendet = jetzt
  if (exit !== undefined) meta.exit = exit
  await schreibeAtomar(datei, `${JSON.stringify(meta, null, 2)}\n`)
  return meta
}

export async function schreibeAbschluss(ziel, job, { exit, runId = null } = {}) {
  job.exit = exit
  await schreibeExit(ziel, { exit, runId, contract: job.contract ?? null })
  await schreibeMeta(ziel, job, { runId, exit, beendet: true })
}

export function runStore({ AGENTS, RES, RUNS, ARCHIV, LOCK, LOG, TOKEN, ARCHIV_MAX, planFehler, neueJobs }) {
  const gibtEs = (p) => existsSync(p)
  let hatLock = false
  // Manifest-Schreibvorgaenge laufen im Daemon-Prozess parallel (Worker bis AGENT_MAX_WORKERS);
  // Write+rename auf dasselbe Ziel kollidiert dann auf Windows mit EPERM.
  let schreibKette = Promise.resolve()


  async function lastRun() {
    const text = await readFile(AGENTS, 'utf8')
    const treffer = text.match(/^Last run:\s*(\d+)\s*$/m)
    return treffer ? Number(treffer[1]) : 0
  }

  async function hoechsteRunNummer() {
    let hoechste = await lastRun()
    for (const basis of [RES, ARCHIV]) {
      if (!gibtEs(basis)) continue
      for (const name of await readdir(basis)) {
        if (/^\d+$/.test(name)) hoechste = Math.max(hoechste, Number(name))
      }
    }
    return hoechste
  }

  async function setLastRun(nummer) {
    const text = await readFile(AGENTS, 'utf8')
    const neu = text.replace(/^Last run:[ \t]*\d+[ \t]*$/m, `Last run: ${nummer}`)
    if (neu === text) throw new Error('Last run Zeile fehlt in AGENTS.md')
    await schreibeAtomar(AGENTS, neu)
  }

  async function lockGehoertMir() {
    try {
      const daten = JSON.parse(await readFile(path.join(LOCK, 'pid.json'), 'utf8'))
      return daten.token === TOKEN
    } catch {
      return false
    }
  }

  async function speichere(run) {
    const auftrag = async () => {
      if (run.abgeschlossen) return
      const text = JSON.stringify(
        run.manifest,
        (schluessel, wert) =>
          schluessel === 'env' && wert && typeof wert === 'object'
            ? Object.fromEntries(Object.keys(wert).map((k) => [k, '***']))
            : wert,
        2,
      )
      if (hatLock && !(await lockGehoertMir())) throw new Error('Lock verloren: fremder Daemon besitzt die Runtime')
      await schreibeAtomar(path.join(run.pfad, 'manifest.json'), `${text}\n`)
    }
    // Ein Schreibvorgang prozessweit zur Zeit: zwei Worker duerfen nicht denselben
    // Manifest-Pfad gleichzeitig ersetzen.
    const naechste = schreibKette.then(auftrag, auftrag)
    schreibKette = naechste.catch(() => {})
    return naechste
  }

  function pidLebt(pid) {
    try {
      process.kill(pid, 0)
      return true
    } catch {
      return false
    }
  }

  async function sperre() {
    for (let versuch = 0; versuch < 3; versuch += 1) {
      const tmp = `${LOCK}.tmp-${process.pid}-${randomUUID()}`
      try {
        await rm(tmp, { recursive: true, force: true })
        await mkdir(tmp)
        await writeFile(path.join(tmp, 'pid.json'), `${JSON.stringify({ pid: process.pid, token: TOKEN, seit: new Date().toISOString() })}\n`, 'utf8')
        await benenneUm(tmp, LOCK)
        hatLock = true
        return true
      } catch {
        await rm(tmp, { recursive: true, force: true }).catch(() => {})
        try {
          const alt = JSON.parse(await readFile(path.join(LOCK, 'pid.json'), 'utf8')).pid
          if (pidLebt(alt)) return false
        } catch {
          // Lock ohne lesbare PID ist stale.
        }
        await rm(LOCK, { recursive: true, force: true })
      }
    }
    return false
  }

  async function freigeben() {
    try {
      const alt = JSON.parse(await readFile(path.join(LOCK, 'pid.json'), 'utf8'))
      if (alt.token === TOKEN) await rm(LOCK, { recursive: true, force: true })
    } catch {
      // Lock fehlt bereits.
    }
  }

  async function archiviere(run) {
    if (!gibtEs(run.pfad)) return false
    await mkdir(ARCHIV, { recursive: true })
    await mkdir(path.dirname(LOG), { recursive: true })
    const ziel = path.join(ARCHIV, String(run.nummer))
    if (gibtEs(ziel)) {
      await appendFile(LOG, `${new Date().toISOString()} ARCHIV_BLOCK ziel existiert: ${ziel}\n`).catch(() => {})
      return false
    }
    try {
      await benenneUm(run.pfad, ziel)
    } catch (fehler) {
      await appendFile(LOG, `${new Date().toISOString()} ARCHIV_FALLBACK ${run.pfad} -> ${ziel}: ${fehler.message}\n`).catch(() => {})
      await cp(run.pfad, ziel, { recursive: true, force: true })
      const quelle = await readFile(path.join(run.pfad, 'manifest.json'), 'utf8')
      const kopie = await readFile(path.join(ziel, 'manifest.json'), 'utf8')
      if (quelle !== kopie) throw new Error('Archivkopie ist unvollstaendig')
      await rm(run.pfad, { recursive: true, force: true })
      await appendFile(LOG, `${new Date().toISOString()} ARCHIV_FALLBACK_OK ${ziel}\n`).catch(() => {})
    }
    run.pfad = ziel
    const nummern = (await readdir(ARCHIV)).filter((n) => /^\d+$/.test(n)).sort((a, b) => Number(a) - Number(b))
    for (const alt of nummern.slice(0, Math.max(0, nummern.length - ARCHIV_MAX))) {
      await rm(path.join(ARCHIV, alt), { recursive: true, force: true })
    }
    return true
  }

  async function archiviereAbgeschlossene() {
    if (!gibtEs(RES)) return
    for (const name of await readdir(RES)) {
      if (!/^\d+$/.test(name)) continue
      const pfad = path.join(RES, name)
      const datei = path.join(pfad, 'manifest.json')
      if (!gibtEs(datei)) continue
      try {
        const manifest = JSON.parse(await readFile(datei, 'utf8'))
        if (manifest.status !== 'running' && manifest.commit === 'done') {
          await archiviere({ nummer: Number(name), pfad })
        }
      } catch (fehler) {
        await mkdir(path.dirname(LOG), { recursive: true }).catch(() => {})
        await appendFile(LOG, `${new Date().toISOString()} ARCHIV_FEHLER ${pfad}: ${fehler.message}\n`).catch(() => {})
      }
    }
  }

  async function neuesterOffener() {
    if (!gibtEs(RES)) return null
    const nummern = (await readdir(RES)).filter((n) => /^\d+$/.test(n)).map(Number).sort((a, b) => a - b)
    for (const nummer of nummern) {
      const pfad = path.join(RES, String(nummer))
      const datei = path.join(pfad, 'manifest.json')
      if (!gibtEs(datei)) continue
      const manifest = JSON.parse(await readFile(datei, 'utf8'))
      const offen = manifest.status === 'running' || manifest.commit === 'pending'
      if (offen) return { nummer, pfad, manifest }
    }
    return null
  }

  function jobVerzeichnis(run, job) {
    if (!job) return path.join(run.pfad, 'jobs', '000')
    return job.flach ? run.pfad : path.join(run.pfad, 'jobs', job.nr)
  }

  async function neuenRun(plan, requestId) {
    const fehler = planFehler(plan)
    if (fehler) throw new Error(fehler)
    await mkdir(RES, { recursive: true })
    let nummer = (await hoechsteRunNummer()) + 1
    let pfad = path.join(RES, String(nummer))
    for (;;) {
      try {
        await mkdir(pfad, { recursive: false })
        break
      } catch (fehler) {
        if (fehler.code !== 'EEXIST') throw fehler
        nummer += 1
        pfad = path.join(RES, String(nummer))
      }
    }
    const manifest = {
      run: nummer,
      request: requestId,
      name: plan.name ?? `lauf-${nummer}`,
      status: 'running',
      gestartet: new Date().toISOString(),
      beendet: null,
      commit: 'none',
      checkpoint: { phase: 'none', todoHash: null, todos: [], report: null, seit: null, fehlt: [] },
      jobs: neueJobs(plan.jobs, 0, null),
    }
    const run = { nummer, pfad, manifest }
    await speichere(run)
    return run
  }

  async function aktualisiereMeta(ziel, job) {
    if (!gibtEs(path.join(ziel, 'meta.json'))) return
    await schreibeMeta(ziel, job, { beendet: false }).catch(() => {})
  }

  async function fehlerSatz(ziel, job, runId, text, exit) {
    await mkdir(ziel, { recursive: true })
    const jobDatei = path.join(ziel, 'job.json')
    if (!gibtEs(jobDatei)) {
      await writeFile(jobDatei, `${JSON.stringify(jobAnfrage(job), null, 2)}\n`, 'utf8')
    }
    await writeFile(path.join(ziel, 'result.md'), text, 'utf8')
    const logDatei = path.join(ziel, 'run.log')
    const logZeile = `${new Date().toISOString()} RUNTIME-FEHLER exit=${exit}\n`
    if (gibtEs(logDatei)) await appendFile(logDatei, logZeile, 'utf8').catch(() => {})
    else await writeFile(logDatei, logZeile, 'utf8')
    job.exit = exit
    if (!job.contract) job.contract = { ok: false, status: 'blocked', grund: 'Runtime-Fehler', versuche: 0 }
    await schreibeAbschluss(ziel, job, { exit, runId })
  }

  async function flachZuJobs(run, job) {
    if (!job.flach) return ''
    const ziel = path.join(run.pfad, 'jobs', job.nr)
    const jobQuelle = path.join(run.pfad, 'job.json')
    let originalJob = null
    const bewegt = []
    const verschiebe = async (quelle, datei) => {
      try {
        await benenneUm(quelle, datei)
      } catch {
        await cp(quelle, datei, { force: true })
        await rm(quelle, { force: true })
      }
    }
    try {
      originalJob = gibtEs(jobQuelle) ? await readFile(jobQuelle, 'utf8') : null
      await mkdir(ziel, { recursive: true })
      for (const name of ['job.json', 'meta.json', 'result.md', 'run.log', 'exit.json', 'modellstart.json']) {
        const quelle = path.join(run.pfad, name)
        if (!gibtEs(quelle)) continue
        await verschiebe(quelle, path.join(ziel, name))
        bewegt.push([quelle, path.join(ziel, name)])
      }
      job.flach = false
    } catch (fehler) {
      for (const [quelle, datei] of bewegt.reverse()) {
        try {
          await verschiebe(datei, quelle)
        } catch {
          // Rollback best effort: der urspruengliche Fehler bleibt sichtbar.
        }
      }
      if (originalJob && gibtEs(jobQuelle)) {
        await writeFile(jobQuelle, originalJob, 'utf8').catch(() => {})
      }
      return `Layoutmigration fehlgeschlagen: ${fehler.message}`
    }
    return ''
  }

  return {
    lastRun, setLastRun, speichere, lockGehoertMir,
    sperre, freigeben, archiviere, archiviereAbgeschlossene, neuesterOffener,
    jobVerzeichnis, pidLebt, neuenRun, aktualisiereMeta, fehlerSatz, flachZuJobs,
  }
}
