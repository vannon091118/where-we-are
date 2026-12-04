// context-kompression.mjs — After-Tool-Use Hook für Kontext-Kompression
// Regelt AGENTS.md Regel 12: jede Kompression als eigene Datei unter
// .agents/kompression/JJJJ-MM-TT-HHMM-<kurzthema>.md
//
// Aufruf: node .agents_factory/ci/kompression.mjs <payload-json-via-stdin>
// Der Hook schreibt selbst eine Datei unter .agents/kompression/;
// dieser Pfad wird intern ausgeschlossen -> keine Rekursion.

import { appendFileSync, existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs'
import { execFileSync } from 'node:child_process'
import path from 'node:path'

const ROOT = path.resolve(import.meta.dirname, '..', '..')
const KOMPRESSION_DIR = path.join(ROOT, '.agents', 'kompression')
const HOOKS_LOG = path.join(ROOT, '.agents_factory', 'state', 'hooks.jsonl')
const DATUM = new Date()
const pad = (n) => String(n).padStart(2, '0')
const STEM = `${DATUM.getFullYear()}-${pad(DATUM.getMonth() + 1)}-${pad(DATUM.getDate())}-${pad(DATUM.getHours())}${pad(DATUM.getMinutes())}` // JJJJ-MM-TT-HHMM

function liesJSON(datei, fallback) {
  try {
    return JSON.parse(readFileSync(datei, 'utf8') || '{}')
  } catch {
    return fallback
  }
}

function gitStatus() {
  try {
    return execFileSync('git', ['status', '--porcelain'], {
      cwd: ROOT,
      encoding: 'utf8',
    })
      .split(/\r?\n/)
      .filter((z) => z.trim())
      .map((z) => z.trim())
  } catch {
    return []
  }
}

function letzteHooks(n = 10) {
  try {
    const zeilen = readFileSync(HOOKS_LOG, 'utf8').split(/\r?\n/).filter((z) => z.trim())
    return zeilen.slice(-n).map((z) => JSON.parse(z))
  } catch {
    return []
  }
}

function themaAusPayload(payload) {
  const eingabe = payload.tool_input ?? {}
  const pfad = eingabe.file_path ?? eingabe.path ?? ''
  const befehl = eingabe.command ?? ''
  // Post-Commit-Erkennung: wenn ein Befehl ein git commit enthaelt.
  if (/^git\s+commit\b/i.test(befehl) || /--all|--amend|\bgit commit\b/.test(befehl)) return 'post-commit'
  if (pfad) {
    const base = path.basename(pfad)
    return base.replace(/\.[^/.]+$/, '').replace(/[^a-z0-9]/gi, '-').toLowerCase() || 'datei'
  }
  const werkzeug = String(payload.tool_name ?? '').toLowerCase()
  // Tool-Namen wie Bash werden geglättet.
  if (werkzeug === 'bash' || werkzeug === 'run_command') {
    // Versuche aus dem Befehl ein Thema zu extrahieren.
    const match = String(befehl).match(/\b(npm|node|python|git|make|cargo|gradle)\b/)
    if (match) return `tool-${match[1]}`
  }
  return werkzeug || 'generisch'
}

function hauptinhalt() {
  return `# Kontext-Kompression ${DATUM.toISOString()}

## Auftrag
(Nicht ausgefuellt — Main-Agent traegt den Auftrag hier ein.)

## Gelesene Regeln und Vertraege
- AGENTS.md — Regelsatz Rang 1 (Regel 12: Kontext-Kompression)
- docs/00-governance/engineering-guardrails.md
- docs/00-governance/preflight-contract.md

## Stand von Baum und Pipeline
- Branch: ${gitBranch}
- Letzter Commit: ${gitLastCommit}
- Getrackte Änderungen:
${gitStatusListe()}

## Letzte Tool-Uses (aus hooks.jsonl)
${hookListe()}

## Entscheidungen mit Grund
(Nicht ausgefuellt — Main-Agent traegt Entscheidungen hier ein.)

## Offene Punkte
(Nicht ausgefuellt — Main-Agent traegt offene Punkte hier ein.)

## Naechster Schritt
(Nicht ausgefuellt — Main-Agent traegt den naechsten Schritt hier ein.)

---
Diese Datei ist ein Protokoll, keine zweite Wahrheit. Widerspricht sie dem Baum, gilt der Baum.
`
}

function gitBranch() {
  try {
    return execFileSync('git', ['branch', '--show-current'], { cwd: ROOT, encoding: 'utf8' }).trim()
  } catch {
    return 'unbekannt'
  }
}

function gitLastCommit() {
  try {
    return execFileSync('git', ['log', '-1', '--oneline'], { cwd: ROOT, encoding: 'utf8' }).trim()
  } catch {
    return 'unbekannt'
  }
}

function gitStatusListe() {
  const dateien = gitStatus()
  if (!dateien.length) return '  (keine)'
  return dateien.map((d) => `  - ${d}`).join('\n')
}

function hookListe() {
  const hooks = letzteHooks(8)
  if (!hooks.length) return '  (keine Protokoll-Eintrage)'
  return hooks
    .map((h) => `  - ${h.zeit} ${h.zeitpunkt} ${h.typ} ${h.werkzeug ?? '-'}${h.datei ? ` -> ${h.datei}` : ''}${h.exit !== undefined ? ` exit=${h.exit}` : ''}`)
    .join('\n')
}

function main() {
  const roh = readFileSync(0, 'utf8')
  let payload
  try {
    payload = JSON.parse(roh || '{}')
  } catch {
    payload = {}
  }

  const eingabe = payload.tool_input ?? {}
  const pfad = eingabe.file_path ?? eingabe.path ?? ''
  const relativ = pfad ? path.relative(ROOT, path.isAbsolute(pfad) ? pfad : path.resolve(ROOT, pfad)) : ''

  // Selbst-Ausschluss: Kompressionsdateien schreiben niemals eine neue Kompression.
  const segmente = relativ.split(/[\\/]/)
  if (segmente[0] === '.agents' && segmente[1] === 'kompression') {
    process.exit(0)
  }

  // Keine Kompression bei reinen Lese-Tools, es sei denn, eine Datei wurde veraendert.
  const werkzeug = String(payload.tool_name ?? '')
  const schreibend = ['Write', 'Edit', 'MultiEdit', 'NotebookEdit'].includes(werkzeug)
  if (!schreibend && !relativ) {
    process.exit(0)
  }

  mkdirSync(KOMPRESSION_DIR, { recursive: true })

  const dateiName = `${STEM}-${themaAusPayload(payload)}.md`
  const zielPfad = path.join(KOMPRESSION_DIR, dateiName)

  if (existsSync(zielPfad)) {
    // Gleiches Thema im selben Minute-Fenster: anhaengen statt ueberschreiben.
    appendFileSync(zielPfad, '\n\n---\n## Nachtrag (gleiches Minute-Fenster)\n' + hauptinhalt().split('\n').slice(4).join('\n'), 'utf8')
  } else {
    writeFileSync(zielPfad, hauptinhalt(), 'utf8')
  }

  console.error(`[kompression] ${zielPfad}`)
  process.exit(0)
}

main()
