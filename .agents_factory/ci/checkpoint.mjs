// Workflow-Checkpoint der Werkbank: Status.0/Status.1/COMMIT.OK, TODO-Quittung und Hooks.
// Der Zustand liegt in drei Root-Dateien; die Sperre fuer Git tragen die Hooks.
import { spawnSync } from 'node:child_process'
import { createHash } from 'node:crypto'
import {
  chmodSync,
  closeSync,
  existsSync,
  lstatSync,
  mkdirSync,
  openSync,
  readFileSync,
  rmSync,
  statSync,
  writeFileSync,
} from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

export const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
export const STATUS0 = path.join(ROOT, 'Status.0')
export const STATUS1 = path.join(ROOT, 'Status.1')
export const COMMIT_OK = path.join(ROOT, 'COMMIT.OK')
export const HOOKS_DIR = path.join(ROOT, '.agents_factory', 'hooks')

// Eine TODO-Zeile ist die einzige Quittung: stabile ID, Kurztext, Herkunft.
// Der Haken ist reine Workflow-Quittung und zaehlt nicht zum Aufgabenbestand.
const TODO_ZEILE = /^\s*[-*]\s*\[([ xX])\]\s*(T-\d+)\s*(?:[—–:-]\s*)?(.+?)\s*$/

export function leseTodos(text) {
  const liste = []
  for (const zeile of String(text).split(/\r?\n/)) {
    const treffer = zeile.match(TODO_ZEILE)
    if (!treffer) continue
    liste.push({ id: treffer[2], erledigt: treffer[1].toLowerCase() === 'x', text: treffer[3].trim() })
  }
  return liste
}

export function normalisiereTodos(liste) {
  return liste.map((eintrag) => `${eintrag.id} ${eintrag.text.replace(/\s+/g, ' ').trim()}`).join('\n')
}

// Abhaken aendert den Hash nicht, jede Text- oder ID-Aenderung schon.
export const hashTodos = (liste) => createHash('sha256').update(normalisiereTodos(liste), 'utf8').digest('hex')

export function leseStatus() {
  const status0 = existsSync(STATUS0)
  const status1 = existsSync(STATUS1)
  let commitOk = { vorhanden: false, leer: false, symlink: false }
  if (existsSync(COMMIT_OK)) {
    try {
      const info = lstatSync(COMMIT_OK)
      commitOk = { vorhanden: true, leer: statSync(COMMIT_OK).size === 0, symlink: info.isSymbolicLink() }
    } catch {
      commitOk = { vorhanden: true, leer: false, symlink: false }
    }
  }
  return { status0, status1, commitOk }
}

// Status.1 hat Vorrang: solange er existiert, blockieren die vier Hooks commit, push und merge.
export function pruefeFreigabe() {
  const stand = leseStatus()
  if (stand.status1) return { ok: false, grund: 'Status.1 vorhanden: Modelllauf nicht quittiert' }
  if (!stand.status0) return { ok: false, grund: 'Status.0 fehlt: Ausgangszustand nicht im Klon' }
  if (!stand.commitOk.vorhanden) return { ok: false, grund: 'COMMIT.OK fehlt: keine Freigabe' }
  if (stand.commitOk.symlink) return { ok: false, grund: 'COMMIT.OK ist ein Symlink, keine Freigabe' }
  if (!stand.commitOk.leer) return { ok: false, grund: 'COMMIT.OK ist nicht leer, keine Freigabe' }
  return { ok: true, grund: '' }
}

// Nur der erste Uebergang zaehlt: 'wx' legt Status.1 atomar an, Verlierer sehen EEXIST.
export function beginneModelllauf(herkunft = '') {
  let erstellt = false
  try {
    const fd = openSync(STATUS1, 'wx')
    writeFileSync(
      fd,
      `STATUS 1\nModelllauf aktiv\n${herkunft ? `Herkunft: ${herkunft}\n` : ''}Gestartet: ${new Date().toISOString()}\n`,
    )
    closeSync(fd)
    erstellt = true
  } catch (fehler) {
    if (fehler.code !== 'EEXIST') throw fehler
  }
  // Eine alte Freigabe darf neben Status.1 nicht bestehen bleiben.
  rmSync(COMMIT_OK, { force: true })
  return erstellt
}

// Freigabe erst nach bestandener Quittung: Status.0 bleibt unveraendert.
export function gibFrei() {
  rmSync(STATUS1, { force: true })
  // Erst entfernen: ein Symlink wuerde sonst in sein Ziel schreiben.
  rmSync(COMMIT_OK, { force: true })
  writeFileSync(COMMIT_OK, '')
}

export function entferneFreigabe() {
  rmSync(COMMIT_OK, { force: true })
}

export function hookStatus() {
  const gesetzt = spawnSync('git', ['config', '--get', 'core.hooksPath'], { cwd: ROOT, encoding: 'utf8' })
  const pfad = (gesetzt.stdout ?? '').trim()
  const vorhanden = ['pre-commit', 'pre-push', 'pre-merge-commit', 'post-merge'].filter((name) =>
    existsSync(path.join(HOOKS_DIR, name)),
  )
  return { hooksPath: pfad, aktiv: pfad === '.agents_factory/hooks', vorhanden }
}

const HOOK_ARTEN = {
  'pre-commit': 'pruefen',
  'pre-push': 'pruefen',
  'pre-merge-commit': 'pruefen',
  'post-merge': 'freigabe-entfernen',
}

// Die bestehende Einrichtung (run.mjs --init) aktiviert die Hooks; kein zweiter Weg.
export function installiereHooks() {
  mkdirSync(HOOKS_DIR, { recursive: true })
  for (const [name, art] of Object.entries(HOOK_ARTEN)) {
    const ziel = path.join(HOOKS_DIR, name)
    writeFileSync(
      ziel,
      `#!/bin/sh\n# Werkbank-Hook ${name}: Sperre und Freigabe kommen aus checkpoint.mjs.\nexec node "$(git rev-parse --show-toplevel)/.agents_factory/ci/hooks.mjs" ${art}\n`,
    )
    try {
      chmodSync(ziel, 0o755)
    } catch {
      // Windows ohne POSIX-Rechte: Git fuer Windows ruft den Hook ueber seine sh.
    }
  }
  const lauf = spawnSync('git', ['config', 'core.hooksPath', '.agents_factory/hooks'], { cwd: ROOT, encoding: 'utf8' })
  return { hooks: Object.keys(HOOK_ARTEN), aktiv: lauf.status === 0, fehler: (lauf.stderr ?? '').trim() }
}

