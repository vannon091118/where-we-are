// E7-Messung: Der kleine Zyklus hat zwei Planjobs, der Standard fuenf. Die
// Laufzeit hier ist die Planerzeugung, nicht die Modelllaufzeit; das wird
// getrennt ausgewiesen, statt eine Zahl zu erfinden.
import assert from 'node:assert/strict'
import { performance } from 'node:perf_hooks'
import { zyklusPlan } from '../zyklus-plan.mjs'

const normal = zyklusPlan('Messung', false, 'm')
const klein = zyklusPlan('Messung', true, 'm')
assert.equal(normal.jobs.length, 5)
assert.equal(klein.jobs.length, 2)

const messen = (kleinModus) => {
  const start = performance.now()
  for (let i = 0; i < 5000; i += 1) zyklusPlan('Messung', kleinModus, 'm')
  return performance.now() - start
}
const normalMs = messen(false)
const kleinMs = messen(true)
console.log(`KLEIN JOBS normal=${normal.jobs.length} klein=${klein.jobs.length}`)
console.log(`KLEIN PLAN_MS normal=${normalMs.toFixed(3)} klein=${kleinMs.toFixed(3)}`)
assert.ok(klein.jobs.length < normal.jobs.length)
console.log('KLEIN PASS: 2 Planjobs statt 5; Runtime-distill kommt in beiden Faellen hinzu')
