#!/usr/bin/env node
// Erzeugt tools/werkbank-golden-vorfassung.json aus der Fassung VOR dem Schnitt.
// Quelle ist der Stand a416ffd:tools/werkbank-live.mjs (eine Datei, 456 Zeilen).
// Gelesen wird nur alles bis zur Ausfuehrungsmarke; Dateizugriffe sind gesperrt,
// damit die Ausgabe allein vom Fixture abhaengt. Aufruf:
//   node tools/werkbank-vorfassung.mjs
import { execFileSync } from 'node:child_process'
import { createHash } from 'node:crypto'
import { writeFileSync } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { FEST, GEOMETRIE } from './werkbank-test.mjs'

const HIER = path.dirname(fileURLToPath(import.meta.url))
const ROOT = path.resolve(HIER, '..')
const STAND = 'a416ffd'
const QUELLE = 'tools/werkbank-live.mjs'
const ZIEL = path.join(HIER, 'werkbank-golden-vorfassung.json')
const ANSI = /\x1b\[[0-9;]*[A-Za-z]/g

const alt = execFileSync('git', ['show', `${STAND}:${QUELLE}`], { encoding: 'utf8', cwd: ROOT })
const zeilen = alt.split('\n')
const marke = zeilen.findIndex((z) => z.startsWith('const start = zustand('))
if (marke < 0) throw new Error(`Ausfuehrungsmarke fehlt in ${STAND}:${QUELLE}`)
const rumpf = zeilen
  .slice(0, marke)
  .filter((z) => !z.startsWith('import ') && !z.startsWith('#!'))
  .join('\n')
  .replace(/import\.meta\.url/g, "'/x/y.mjs'")

// Jeder Dateizugriff ist ein Fehler: der Altstand darf nur rechnen, nicht lesen.
const fsStub = new Proxy({}, { get: () => () => { throw new Error('Dateizugriff im Altstand gesperrt') } })
const pfadStub = { resolve: () => '/x', dirname: () => '/x', join: (...a) => a.join('/'), relative: () => 'x', sep: '/' }
const fakeProcess = { stdout: { columns: GEOMETRIE.breite, rows: GEOMETRIE.hoehe, write: () => {} }, argv: [], exit: () => {} }
const zeilenBauen = new Function('process', 'fs', 'path', 'fileURLToPath', `${rumpf}\nreturn zeilenBauen`)(
  fakeProcess, fsStub, pfadStub, () => '/x/y.mjs',
)

const roh = {
  'panel-1': zeilenBauen(FEST, 1, 1),
  'panel-2': zeilenBauen(FEST, 1, 2),
  'panel-3': zeilenBauen(FEST, 1, 3),
  'leer-panel-1': zeilenBauen({ ...FEST, run: null }, 0, 1),
}
const ist = {
  quelle: `${QUELLE} @ ${STAND} (Zeilen 1-${marke - 1})`,
  text: Object.fromEntries(Object.entries(roh).map(([k, v]) => [k, v.replace(ANSI, '')])),
  digest: Object.fromEntries(Object.entries(roh).map(([k, v]) => [k, createHash('sha256').update(v).digest('hex')])),
}
writeFileSync(ZIEL, `${JSON.stringify(ist, null, 2)}\n`, 'utf8')
console.log(`WERKBANK: Vorfassung gerendert (${Object.keys(ist.text).length} Ansichten aus ${STAND})`)
