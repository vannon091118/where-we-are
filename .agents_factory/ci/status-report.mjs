// Kurzstatus: Marken, offener Run, Inbox, Daemon und Evidence in einer Zeile.
import { existsSync } from 'node:fs'
import { readdir } from 'node:fs/promises'

export function statusReport({ RES, INBOX, neuesterOffener, lastRun, brunning, leseStatus }) {
  return async function status() {
    const offen = await neuesterOffener()
    const stand = leseStatus()
    const git = stand.status0 && !stand.status1 && stand.commitOk.leer ? 'frei' : 'gesperrt'
    const evidenzPfad = `${RES}/evidence`
    const evidenz = existsSync(evidenzPfad) ? (await readdir(evidenzPfad)).length : 0
    if (!offen) {
      const n = await lastRun()
      const inbox = existsSync(INBOX) ? (await readdir(INBOX)).filter((x) => x.endsWith('.json')).length : 0
      console.log(`KEIN_OFFENER_LAUF LAST_RUN=${n} INBOX=${inbox} DAEMON=${(await brunning()) ? 'laeuft' : 'aus'} GIT=${git} EVIDENCE=${evidenz}`)
      return 0
    }
    const zaehler = (s) => offen.manifest.jobs.filter((j) => j.status === s).length
    console.log(
      `RUN=${offen.nummer} STATUS=${offen.manifest.status} COMMIT=${offen.manifest.commit} CHECKPOINT=${offen.manifest.checkpoint?.phase ?? 'keins'} GIT=${git}`,
    )
    console.log(`OFFEN=${zaehler('offen')} LAEUFT=${zaehler('laufend')} OK=${zaehler('ok')} FEHLER=${zaehler('fehler')}`)
    return 0
  }
}
