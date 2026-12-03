// Jeder Testlauf bekommt einen eigenen State. reviews.mjs liest
// AGENT_STATE_DIR lazy bei jedem Zugriff; die Reihenfolge ist trotzdem sauber
// vor dem ersten Schreibzugriff gesetzt.
import { mkdtempSync, rmSync } from 'node:fs'
import os from 'node:os'
import path from 'node:path'

const testState = mkdtempSync(path.join(os.tmpdir(), 'wwa-state-'))
process.env.AGENT_STATE_DIR = testState
process.on('exit', () => {
  rmSync(testState, { recursive: true, force: true })
})

export const TEST_STATE_BASIS = testState
