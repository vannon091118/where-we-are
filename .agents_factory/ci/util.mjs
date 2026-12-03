// Gemeinsamer Zeitstempel für Run-IDs; ein Format für alle Einstiegspunkte.
import { randomUUID } from 'node:crypto'
import { rename, rm, writeFile } from 'node:fs/promises'

export const stamp = () => new Date().toISOString().replace(/[:.]/g, '-').slice(0, 19)

// Ein atomarer Schreibpfad für Manifeste, Reports und Marker-Ableger: Write in
// eine eindeutige Tempdatei, dann Rename. Windows kann zwischen Write und
// Rename kurz EPERM/EACCES/EBUSY melden (Virenscanner, Sync); dann wird ohne
// Timer nur der Event-Loop gewechselt. Kein Sleep, kein Polling.
export async function schreibeAtomar(ziel, text) {
  const tmp = `${ziel}.tmp-${process.pid}-${randomUUID()}`
  await writeFile(tmp, text, 'utf8')
  let letzter = null
  for (let versuch = 0; versuch < 5; versuch += 1) {
    try {
      await rename(tmp, ziel)
      return
    } catch (fehler) {
      letzter = fehler
      if (!['EPERM', 'EACCES', 'EBUSY'].includes(fehler.code)) break
      await new Promise((fertig) => setImmediate(fertig))
    }
  }
  await rm(tmp, { force: true }).catch(() => {})
  throw letzter
}

// Derselbe Umgang mit kurzen Windows-Handles für Verzeichnis-Moves (Archiv,
// Quarantäne, Job-Layout). Der Aufrufer behält seinen cp/rm-Fallback.
export async function benenneUm(quelle, ziel) {
  let letzter = null
  for (let versuch = 0; versuch < 5; versuch += 1) {
    try {
      await rename(quelle, ziel)
      return
    } catch (fehler) {
      letzter = fehler
      if (!['EPERM', 'EACCES', 'EBUSY'].includes(fehler.code)) break
      await new Promise((fertig) => setImmediate(fertig))
    }
  }
  throw letzter
}
