// Job-Ausführung, Output-Contract und Key-Leases. Der Scheduler ruft arbeite();
// diese Datei kennt keinen Scheduler und keine CLI.
import { spawn, spawnSync } from 'node:child_process'
import { closeSync, existsSync, openSync } from 'node:fs'
import { appendFile, cp, mkdir, readFile, readdir, rm, writeFile } from 'node:fs/promises'
import path from 'node:path'
import { jobAnfrage, schreibeAbschluss } from './run-store.mjs'

export function jobRuntime({ ROOT, BASE, RUNS, KEYS, LOG, MAX_WORKER, speichere, lockGehoertMir, jobVerzeichnis, fehlerSatz, flachZuJobs, neuerJob, skillsFuer, handoffsAus, handoffPruefung, handoffFaehig, pruefeAusgabe, ladeVertrag, korrekturHinweis, schluessel, pruefeLease, pidLebt }) {
  const gibtEs = (p) => existsSync(p)

async function raeumeLeases() {
  await mkdir(KEYS, { recursive: true })
  for (const name of await readdir(KEYS).catch(() => [])) {
    if (!name.startsWith('key-') || !name.endsWith('.lock')) continue
    const datei = path.join(KEYS, name)
    try {
      const { pid } = JSON.parse(await readFile(datei, 'utf8'))
      if (!pidLebt(pid)) await rm(datei, { force: true })
    } catch {
      await rm(datei, { force: true })
    }
  }
}

async function freierKey() {
  await mkdir(KEYS, { recursive: true })
  await raeumeLeases()
  const liste = await schluessel().catch(() => [])
  const anzahl = Math.max(1, liste.length)
  for (let i = 0; i < Math.min(anzahl, MAX_WORKER); i += 1) {
    const datei = path.join(KEYS, `key-${i}.lock`)
    try {
      const fd = openSync(datei, 'wx')
      closeSync(fd)
      await writeFile(datei, `${JSON.stringify({ pid: process.pid, seit: new Date().toISOString() })}\n`, 'utf8')
      return { index: i, datei }
    } catch {
      // Lease belegt.
    }
  }
  return null
}

async function keyFrei(lease) {
  if (lease) await rm(lease.datei, { force: true })
}

// Freie Leases ohne zu belegen: Grundlage fuer das WAITING_FOR_EVENT-Ereignis.
async function freieLeases() {
  await mkdir(KEYS, { recursive: true })
  const anzahl = Math.max(1, (await schluessel().catch(() => [])).length)
  let frei = 0
  for (let i = 0; i < Math.min(anzahl, MAX_WORKER); i += 1) {
    if (pruefeLease(path.join(KEYS, `key-${i}.lock`)) === 'frei') frei += 1
  }
  return frei
}

async function starte(run, job, env) {
  const aufgeloest = {}
  for (const [k, roh] of Object.entries(job.felder ?? {})) {
    let v = String(roh)
    for (const treffer of [...v.matchAll(/\{\{job:(\d{3})\}\}/g)]) {
      const vor = run.manifest.jobs.find((j) => j.nr === treffer[1])
      const datei = path.join(jobVerzeichnis(run, vor), 'result.md')
      const inhalt = gibtEs(datei) ? await readFile(datei, 'utf8') : ''
      v = v.replaceAll(treffer[0], inhalt)
    }
    aufgeloest[k] = v
  }
  const kontextTeile = []
  if (job.kontext) kontextTeile.push(job.kontext)
  else if (job.herkunft) {
    const vor = run.manifest.jobs.find((j) => j.nr === job.herkunft)
    const vorgaenger = path.join(jobVerzeichnis(run, vor), 'result.md')
    if (gibtEs(vorgaenger)) kontextTeile.push(await readFile(vorgaenger, 'utf8'))
  }
  const kontext = kontextTeile.join('\n\n---\n\n')
  const payload = path.join(jobVerzeichnis(run, job), 'job.json')
  await writeFile(
    payload,
    `${JSON.stringify(jobAnfrage(job, { felder: aufgeloest, kontext, kontextQuelle: job.kontext ? 'handoff' : (job.herkunft ? 'vorgaenger' : ''), contract: { path: '.agents_factory/contracts/output.json', version: 1 } }), null, 2)}\n`,
    'utf8',
  )
  const argumente = [path.join('.agents_factory', 'ci', 'run.mjs'), '--role', job.rolle, '--mode', job.modus, '--payload', path.relative(ROOT, payload)]
  for (const [k, v] of Object.entries(env)) argumente.push('--env', `${k}=${v}`)
  return new Promise((fertig) => {
    const kind = spawn(process.execPath, argumente, { cwd: ROOT, windowsHide: true, env: { ...process.env, AGENT_SYNC: '1' } })
    let aus = ''
    kind.stdout.on('data', (d) => (aus += d))
    kind.stderr.on('data', (d) => (aus += d))
    kind.on('error', (fehler) => fertig({ runId: null, aus: `${aus}\nSTART-FEHLER ${fehler.message}` }))
    kind.on('close', () => {
      const zeile = aus.split(/\r?\n/).find((z) => z.startsWith('RUN=')) ?? ''
      fertig({ runId: zeile.slice(4).trim() || null, aus })
    })
  })
}

async function beende(runId) {
  if (!runId) return
  const datei = path.join(RUNS, runId, 'pid.json')
  if (!gibtEs(datei)) return
  try {
    const pid = JSON.parse(await readFile(datei, 'utf8')).pid
    if (pid) spawnSync('taskkill', ['/PID', String(pid), '/T', '/F'], { stdio: 'ignore' })
  } catch {
    // Prozess war schon beendet.
  }
}

async function pruefeVertrag(text, rolle) {
  return pruefeAusgabe(text, rolle, await ladeVertrag(BASE))
}

async function arbeite(run, job) {
  if (run.abgeschlossen) return
  if (!(await lockGehoertMir())) return
  job.status = 'laufend'
  const ziel = jobVerzeichnis(run, job)
  await mkdir(ziel, { recursive: true })
  const lease = await freierKey()
  if (!lease) {
    // Kein Lease ist kein Fehler, sondern ein Ereignis-Zustand. Der Scheduler
    // weckt den Job, sobald ein Lease frei wird.
    job.status = 'WAITING_FOR_EVENT'
    job.wartetAuf = 'lease'
    job.seit = new Date().toISOString()
    await speichere(run)
    return
  }
  job.key = lease.index
  job.gestartet = new Date().toISOString()
  try {
    const env = {
      ...(job.env ?? {}),
      AGENT_RESULT_DIR: path.relative(ROOT, ziel),
      AGENT_KEY_INDEX: String(lease.index),
      AGENT_KEYS_DIR: path.relative(ROOT, KEYS),
    }
    await speichere(run)
    const { runId, aus } = await starte(run, job, env)
    job.runId = runId
    if (!runId) {
      job.status = 'fehler'
      await fehlerSatz(ziel, job, null, `START FEHLGESCHLAGEN\n\n${aus}\n`, 2)
      return
    }
    const laufDir = path.join(RUNS, runId)
    // E5: Nur ein echter Modellaufruf hinterlaesst diesen Marker. Der Marker
    // wird sofort im Manifest festgehalten, damit ein Abbruch ihn nicht verliert.
    if (gibtEs(path.join(laufDir, 'modellstart.json')) || gibtEs(path.join(ziel, 'modellstart.json'))) {
      run.manifest.modellGestartet = true
      await speichere(run).catch(() => {})
    }
    // AGENT_SYNC: run.mjs kehrt erst zurueck, wenn der Modellprozess beendet ist.
    // starte() wartet auf 'close'; hier wird nur noch die Exit-Datei gelesen.
    // Fehlt sie, bleibt es beim Fehlercode 99 statt bei einer Warteschleife.
    let exit = 99
    if (gibtEs(path.join(laufDir, 'exit.json'))) {
      try {
        exit = JSON.parse(await readFile(path.join(laufDir, 'exit.json'), 'utf8')).exit ?? 99
      } catch {
        exit = 99
      }
    } else {
      await appendFile(LOG, `${new Date().toISOString()} JOB_OHNE_EXIT ${runId}\n`).catch(() => {})
    }
    const quelle = path.join(ziel, 'result.md')
    const frisch = gibtEs(quelle)
    if (job.status === 'fehler' || !(await lockGehoertMir())) return
    let text = frisch ? await readFile(quelle, 'utf8') : ''
    const ohneErgebnis = exit === 0 && !frisch
    if (!text) {
      await writeFile(path.join(ziel, 'result.md'), `EXIT=${exit}\n(kein Ergebnis)\n`, 'utf8')
      text = ''
    }
    if (!gibtEs(path.join(ziel, 'run.log')) && gibtEs(path.join(laufDir, 'run.log'))) {
      await cp(path.join(laufDir, 'run.log'), path.join(ziel, 'run.log'), { force: true })
    }
    if (job.modus === 'llm' && exit === 0 && !ohneErgebnis) {
      const vertrag = await pruefeVertrag(text, job.rolle)
      job.contract = {
        ok: vertrag.ok,
        status: vertrag.status ?? null,
        grund: vertrag.grund ?? null,
        versuche: (job.contract?.versuche ?? 0) + 1,
      }
      if (!vertrag.ok && vertrag.format && !job.korrektur) {
        job.korrektur = true
        job.korrekturHinweis = korrekturHinweis(vertrag.grund, job.rolle)
        job.status = 'offen'
        job.exit = null
        job.runId = null
        await rm(path.join(ziel, 'exit.json'), { force: true }).catch(() => {})
        await speichere(run)
        return
      }
      if (!vertrag.ok) {
        job.status = 'fehler'
        job.exit = vertrag.format ? 95 : 96
        await schreibeAbschluss(ziel, job, { exit: job.exit, runId })
        await speichere(run)
        return
      }
    }
    if (job.modus === 'check' && frisch) {
      const vertrag = await pruefeVertrag(text, job.rolle)
      job.contract = {
        ok: vertrag.ok,
        status: vertrag.status ?? null,
        grund: vertrag.grund ?? null,
        versuche: 1,
      }
      if (vertrag.format) {
        job.status = 'fehler'
        job.exit = 95
        await schreibeAbschluss(ziel, job, { exit: job.exit, runId })
        await speichere(run)
        return
      }
    }
    if (job.modus === 'llm' && frisch && exit !== 0) {
      const vertrag = await pruefeVertrag(text, job.rolle)
      let versuche = job.correktur ? 2 : 1
      try {
        versuche = JSON.parse(await readFile(path.join(ziel, 'meta.json'), 'utf8')).versuche ?? versuche
      } catch {
        // Meta fehlt: Korrekturstand aus dem Pipeline-Job bleibt.
      }
      job.contract = {
        ok: vertrag.ok,
        status: vertrag.status ?? null,
        grund: vertrag.grund ?? null,
        versuche,
      }
    }
    await schreibeAbschluss(ziel, job, { exit, runId })
    job.exit = exit
    job.status = exit === 0 && !ohneErgebnis ? 'ok' : 'fehler'
    if (run.abgeschlossen) return
    if (handoffFaehig.has(job.rolle)) {
      const { liste: handoffs, fehler: handoffFehler } = handoffsAus(text)
      if (handoffFehler.length) job.handoffFehler = [...(job.handoffFehler ?? []), ...handoffFehler]
      for (const h of handoffs) {
        const grund = handoffPruefung(run, job, h)
        if (grund) {
          job.handoffFehler = [...(job.handoffFehler ?? []), `${h.rolle}: ${grund}`]
          continue
        }
        const layoutFehler = await flachZuJobs(run, job)
        if (layoutFehler) {
          job.handoffFehler = [...(job.handoffFehler ?? []), `${h.rolle}: ${layoutFehler}`]
          continue
        }
        run.manifest.jobs.push(
          neuerJob({
            nr: String(run.manifest.jobs.length + 1).padStart(3, '0'),
            rolle: h.rolle,
            modus: h.modus,
            felder: h.felder,
            env: h.env ?? {},
            herkunft: job.nr,
            skills: skillsFuer(h.rolle),
            kontext: h.kontext ?? '',
            kontextQuelle: h.kontext ? 'handoff' : 'vorgaenger',
            kette: [...(job.kette ?? []), job.nr],
            dependsOn: [job.nr],
            tiefe: job.tiefe + 1,
            schluessel: h.schluessel,
          }),
        )
        job.handoffs.push(h.rolle)
      }
    }
  } catch (fehler) {
    job.status = 'fehler'
    await fehlerSatz(ziel, job, job.runId, `RUNTIME-FEHLER ${fehler.message}\n`, 99).catch(async (schreibfehler) => {
      await appendFile(LOG, `${new Date().toISOString()} FEHLERSATZ_FEHLER ${ziel}: ${schreibfehler.message}\n`).catch(() => {})
    })
  } finally {
    job.beendet = new Date().toISOString()
    await keyFrei(lease)
    await speichere(run)
  }
}


  return { raeumeLeases, freierKey, keyFrei, freieLeases, starte, beende, pruefeVertrag, arbeite }
}
