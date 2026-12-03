// Der State-Pfad darf nicht beim Import einfrieren. Dieses Skript setzt die
// Umgebungsvariable erst nach dem Import von reviews.mjs und prueft den Pfad.
import assert from 'node:assert/strict'
import { mkdtempSync, rmSync } from 'node:fs'
import os from 'node:os'
import path from 'node:path'
import { STATE, STATE_BASIS, statePfade } from '../reviews.mjs'

const alt = process.env.AGENT_STATE_DIR
const vorherBasis = STATE_BASIS
const temp = mkdtempSync(path.join(os.tmpdir(), 'factory-state-basis-'))
try {
  process.env.AGENT_STATE_DIR = temp
  const p = statePfade()
  assert.equal(p.QUEUE, path.join(temp, 'reviews', 'queue'))
  assert.equal(STATE_BASIS, temp)
  assert.equal(STATE, path.join(temp, 'reviews'))
  process.env.AGENT_STATE_DIR = alt ?? ''
  if (!alt) delete process.env.AGENT_STATE_DIR
  statePfade()
  assert.equal(STATE_BASIS, vorherBasis)
  console.log('STATE BASIS PASS: AGENT_STATE_DIR wird nach dem Import gelesen')
} finally {
  if (alt === undefined) delete process.env.AGENT_STATE_DIR
  else process.env.AGENT_STATE_DIR = alt
  rmSync(temp, { recursive: true, force: true })
}
