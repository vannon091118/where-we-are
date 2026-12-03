// Regression: der Scheduler darf einen Job im Fenster zwischen Start und
// Statuswechsel genau einmal starten. Ohne das synchrone gestartet-Set wuerde
// der naechste Loop-Durchlauf denselben noch offenen Job erneut aufnehmen.
import assert from 'node:assert/strict'
import { mkdtemp, rm } from 'node:fs/promises'
import os from 'node:os'
import path from 'node:path'
import { scheduler } from '../scheduler.mjs'

const temp = await mkdtemp(path.join(os.tmpdir(), 'wwa-sched-'))
try {
  const starts = new Map()
  const run = {
    nummer: 1,
    pfad: temp,
    manifest: {
      jobs: [
        { nr: '001', rolle: 'harvest', modus: 'check', status: 'offen', dependsOn: [] },
        { nr: '002', rolle: 'reason', modus: 'check', status: 'offen', dependsOn: [] },
      ],
    },
  }
  const { prozess } = scheduler({
    MAX_WORKER: 2,
    MAX_JOBS: 10,
    LOG: path.join(temp, 'runtime.log'),
    lockGehoertMir: async () => true,
    speichere: async () => {},
    reviewVorhanden: () => false,
    arbeite: async (_run, job) => {
      starts.set(job.nr, (starts.get(job.nr) ?? 0) + 1)
      // 001 laesst den Status kurz offen: genau das Fenster, in dem der
      // Scheduler ohne Guard ein zweites Mal starten wuerde.
      if (job.nr === '001') await new Promise((fertig) => setImmediate(fertig))
      job.status = 'ok'
      job.exit = 0
    },
    flachZuJobs: async () => '',
    distillJob: () => ({ nr: '003', rolle: 'distill', modus: 'check', status: 'offen' }),
    sammleReviewPfade: () => [],
    seitenlauf: async () => ({ exit: 0, stdout: '', stderr: '' }),
    naechsteNebenarbeit: () => 'hygiene',
    fehlerSatz: async () => {
      throw new Error('fehlerSatz darf im Regressionsfall nicht laufen')
    },
    jobVerzeichnis: (r, job) => path.join(r.pfad, 'jobs', job.nr),
    freieLeases: async () => 0,
  })
  await prozess(run)
  assert.equal(starts.get('001'), 1, `Job 001 startete ${starts.get('001')}x statt 1x`)
  assert.equal(starts.get('002'), 1, `Job 002 startete ${starts.get('002')}x statt 1x`)
  console.log('SCHEDULER ONCE PASS: je Job genau ein Start im Lock-Check-Fenster')
} finally {
  await rm(temp, { recursive: true, force: true })
}
