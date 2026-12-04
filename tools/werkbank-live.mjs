#!/usr/bin/env node
// Werkbank-Konsole: read-only Live-Ansicht, ereignisgesteuert ueber fs.watch. Aufruf: node tools/werkbank-live.mjs [--run <nr>] [--once] [--json]
// Quelle, Zustand und Darstellung liegen in werkbank-quelle.mjs, werkbank-zustand.mjs
// und werkbank-darstellung.mjs; hier bleibt nur die Verdrahtung.
import { readFileSync, watch } from 'node:fs'
import path from 'node:path'
import { ARCHIV, BASIS, RES, REVIEWS, RUNS, TRACE, jobVerzeichnis, laufendeLaeufe } from './werkbank-quelle.mjs'
import { zustand } from './werkbank-zustand.mjs'
import { zeilenBauen } from './werkbank-darstellung.mjs'

const argv = process.argv.slice(2)
const wert = (n) => (argv.includes(n) ? argv[argv.indexOf(n) + 1] : null)
const sollRun = wert('--run')
// Einspeisbarer Zustand: --zustand <datei> rendert genau dieses JSON statt die
// Runtime zu lesen. Damit ist der --once-Pfad gegen die Golden-Ausgabe pruefbar.
const zustandDatei = wert('--zustand')
const zahl = (n) => (wert(n) ? Number(wert(n)) : undefined)
const geometrie = { breite: zahl('--breite'), hoehe: zahl('--hoehe') }
const alsJson = argv.includes('--json')
const einmal = argv.includes('--once') || alsJson
const schliessen = (liste) => {
  for (const w of liste) {
    try {
      w.close()
    } catch {
      // Schon zu.
    }
  }
}
let beobachter = []
const beobachtet = new Set()
let signatur = ''
let interactive = false
let auswahl = 0
let panel = 1

function zieleFuer(z) {
  const ziele = [RES, ARCHIV, RUNS, path.join(BASIS, 'inbox'), path.join(BASIS, 'keys'), path.join(BASIS, 'runtime.lock'), path.join(REVIEWS, 'queue'), path.join(REVIEWS, 'blockers')]
  if (z.run) {
    ziele.push(path.join(RES, String(z.run.nummer)))
    for (const j of z.run.jobs) ziele.push(jobVerzeichnis(z.run, j))
    for (const j of z.run.jobs) if (j.runId) ziele.push(path.join(RUNS, j.runId))
  }
  for (const r of laufendeLaeufe()) ziele.push(r.dir)
  if (panel === 3) ziele.push(TRACE)
  return [...new Set(ziele)]
}

// Nur neu binden, wenn sich Ziele geaendert haben: kein Abbau im eigenen Callback.
function bewache(z) {
  const ziele = zieleFuer(z)
  const neu = `${panel}|${ziele.join('|')}`
  if (neu !== signatur) {
    signatur = neu
    schliessen(beobachter)
    beobachter = []
    beobachtet.clear()
  }
  // Fehlgeschlagene Pfade werden bei jedem Redraw erneut versucht.
  for (const ziel of ziele) {
    if (beobachtet.has(ziel)) continue
    try {
      beobachter.push(watch(ziel, anstoss))
      beobachtet.add(ziel)
    } catch {
      // Pfad existiert noch nicht.
    }
  }
}

let geplant = false
function anstoss() {
  if (!interactive || geplant) return
  geplant = true
  queueMicrotask(async () => {
    geplant = false
    await neu()
  })
}

const laden = (nr) => (zustandDatei ? JSON.parse(readFileSync(zustandDatei, 'utf8')) : zustand(nr))

async function neu() {
  const z = laden(sollRun)
  if (z.run && auswahl >= z.run.jobs.length) auswahl = Math.max(0, z.run.jobs.length - 1)
  bewache(z)
  process.stdout.write(`\x1b[H${zeilenBauen(z, auswahl, panel, geometrie)}\x1b[J`)
}

const start = laden(sollRun)
if (alsJson) {
  process.stdout.write(`${JSON.stringify(start, null, 2)}\n`)
} else if (einmal || !process.stdout.isTTY) {
  auswahl = Math.max(0, (start.run?.jobs.length ?? 1) - 1)
  process.stdout.write(`${zeilenBauen(start, auswahl, 1, geometrie)}\n`)
} else {
  interactive = true
  process.stdout.write('\x1b[?1049h\x1b[?25l')
  const beenden = () => {
    process.stdout.write('\x1b[?25h\x1b[?1049l')
    schliessen(beobachter)
    process.exit(0)
  }
  process.on('SIGINT', beenden)
  process.on('SIGTERM', beenden)
  process.stdout.on('resize', () => {
    setImmediate(() => {
      process.stdout.write('\x1b[2J')
      void neu()
    })
  })
  process.stdin.setRawMode?.(true)
  process.stdin.resume()
  process.stdin.setEncoding('utf8')
  process.stdin.on('data', async (taste) => {
    if (taste === 'q' || taste === '\u0003') beenden()
    else if (taste === '1') panel = 1
    else if (taste === '2') panel = 2
    else if (taste === '3') panel = 3
    else if (taste === 'j') auswahl += 1
    else if (taste === 'k') auswahl = Math.max(0, auswahl - 1)
    await neu()
  })
  auswahl = Math.max(0, (start.run?.jobs.length ?? 1) - 1)
  await neu()
}
