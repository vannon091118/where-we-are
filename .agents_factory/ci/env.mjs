// Laedt .agents_factory/.env (ohne bestehende Variablen zu ueberschreiben) und sammelt Schluessel.
import { existsSync, readFileSync } from 'node:fs'
import { readFile } from 'node:fs/promises'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { TOKEN_MUSTER } from './secret-pattern.mjs'

export const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')

// Von aussen gelieferte Pfade bleiben im Baum; ein Ausbruch ist ein Fehler, kein Sonderfall.
export function pfadImBaum(roh) {
  const abs = path.resolve(ROOT, String(roh))
  if (abs !== ROOT && !abs.startsWith(ROOT + path.sep)) {
    throw new Error(`Pfad ausserhalb des Baums: ${roh}`)
  }
  return abs
}
const DATEI = path.join(ROOT, '.agents_factory', '.env')

export function ladeEnv() {
  if (!existsSync(DATEI)) return { vorhanden: false, eintraege: 0, datei: DATEI }
  let eintraege = 0
  for (const zeile of readFileSync(DATEI, 'utf8').split('\n')) {
    const bereinigt = zeile.trim()
    if (!bereinigt || bereinigt.startsWith('#')) continue
    const gleich = bereinigt.indexOf('=')
    if (gleich < 1) continue
    const name = bereinigt.slice(0, gleich).trim()
    let wert = bereinigt.slice(gleich + 1).trim()
    if ((wert.startsWith('"') && wert.endsWith('"')) || (wert.startsWith("'") && wert.endsWith("'"))) {
      wert = wert.slice(1, -1)
    }
    if (!wert) continue
    if (!process.env[name]) process.env[name] = wert
    eintraege += 1
  }
  return { vorhanden: true, eintraege, datei: DATEI }
}

const ausListe = (text) => text.split(/[\s,;]+/).map((teil) => teil.trim()).filter(Boolean)

export async function schluessel() {
  const gesammelt = []
  for (const name of ['AGENT_KEYS', 'NVIDIA_API_KEYS', 'NVIDIA_API_KEY', 'NVIDIA_NIM_API_KEY']) {
    if (process.env[name]) gesammelt.push(...ausListe(process.env[name]))
  }
  if (process.env.AGENT_KEYS_FILE) {
    const roh = await readFile(pfadImBaum(process.env.AGENT_KEYS_FILE), 'utf8')
    gesammelt.push(...(roh.match(TOKEN_MUSTER) ?? []))
  }
  return [...new Set(gesammelt)]
}
