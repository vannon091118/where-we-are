// Lease-Pruefung: eine tote PID ist kein belegter Lease. Die Datei wird erst
// umbenannt und dann entfernt, damit ein paralleler Neustart nicht versehentlich
// den frisch angelegten Lease loescht. Lesefehler gelten als belegt, nicht frei.
import { existsSync, readFileSync, renameSync, rmSync } from 'node:fs'

export function pruefeLease(datei) {
  if (!existsSync(datei)) return 'frei'
  let roh
  try {
    roh = readFileSync(datei, 'utf8')
  } catch (fehler) {
    return fehler.code === 'ENOENT' ? 'frei' : 'belegt'
  }
  let pid
  try {
    ;({ pid } = JSON.parse(roh))
  } catch {
    return 'belegt'
  }
  if (pidLebt(pid)) return 'belegt'

  const stale = `${datei}.stale-${process.pid}-${Date.now()}`
  try {
    renameSync(datei, stale)
  } catch (fehler) {
    return fehler.code === 'ENOENT' ? 'frei' : 'belegt'
  }
  try {
    if (readFileSync(stale, 'utf8') !== roh) {
      // Zwischen Lesen und Umbenennen wurde ein neuer Lease angelegt. Den alten
      // Stale-Lease entfernen, aber niemals ueber den frischen zurueckschreiben.
      rmSync(stale, { force: true })
      return 'belegt'
    }
  } catch {
    // Der umbenannte Lease ist nicht mehr lesbar; unten wird er entfernt.
  }
  rmSync(stale, { force: true })
  return 'frei'
}

function pidLebt(pid) {
  const nummer = Number(pid)
  if (!Number.isInteger(nummer) || nummer <= 0) return false
  try {
    process.kill(nummer, 0)
    return true
  } catch (fehler) {
    // EPERM bedeutet: Prozess existiert, wir duerfen ihn nur nicht signalisieren.
    return fehler.code === 'EPERM'
  }
}
