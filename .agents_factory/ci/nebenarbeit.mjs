// Slot-B-Auswahl: Review vor Hygiene vor Fallback. Rein entscheidend, damit
// der Scheduler und der Test dieselbe Funktion benutzen.
import { existsSync } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { reviewVorhanden } from './reviews.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')

export function hygieneNoetig() {
  return ['README.md', 'AGENTS.md', 'docs'].some((p) => existsSync(path.join(ROOT, p)))
}

// `run` wird akzeptiert, damit der Scheduler ohne Adapter aufrufen kann; die
// Entscheidung haengt nur an Review-Queue und Hygiene-Ziel.
export function naechsteNebenarbeit(run = {}) {
  const review = run.reviewVorhanden ?? reviewVorhanden()
  if (review) return 'review'
  const hygiene = run.hygieneNoetig ?? hygieneNoetig()
  if (hygiene) return 'hygiene'
  return 'fallback'
}
