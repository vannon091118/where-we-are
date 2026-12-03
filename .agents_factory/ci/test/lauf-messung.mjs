// Echter Laufbenchmark: kopiert die Runtime in ein temporaeres Root, startet
// einen lokalen Modell-Stub und laesst den Daemon den Plan synchron abarbeiten.
// Gemessen werden Wandzeit und tatsaechlich angefragte Jobs, nicht nur die
// Planerzeugung. Kein Produktions-State wird angefasst.
import assert from 'node:assert/strict'
import { spawn } from 'node:child_process'
import { cp, mkdir, mkdtemp, readFile, rm, writeFile } from 'node:fs/promises'
import http from 'node:http'
import os from 'node:os'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { performance } from 'node:perf_hooks'
import { zyklusPlan } from '../zyklus-plan.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../../..')
const lauf = (befehl, argumente, optionen = {}) =>
  new Promise((fertig) => {
    const kind = spawn(befehl, argumente, { ...optionen, windowsHide: true })
    let stdout = ''
    let stderr = ''
    kind.stdout?.on('data', (d) => (stdout += d))
    kind.stderr?.on('data', (d) => (stderr += d))
    // Kein Timer: das Kommando endet durch seinen echten Exit. Haengt es, ist
    // das ein Befund und kein Grund, es stillschweigend abzuschiessen.
    kind.on('close', (code) => {
      fertig({ code: code ?? 1, stdout, stderr })
    })
  })

let stubAnfragen = 0
const stub = http.createServer((anfrage, antwort) => {
  stubAnfragen += 1
  let roh = ''
  anfrage.on('data', (d) => (roh += d))
  anfrage.on('end', () => {
    let text = ''
    try {
      text = JSON.parse(roh).messages.map((m) => m.content).join('\n')
    } catch {
      text = roh
    }
    const rolle = /Destillation/i.test(text)
      ? 'distill'
      : /Crosscheck/i.test(text)
        ? 'crosscheck'
        : /Static/i.test(text)
          ? 'static-analyst'
          : /Editor/i.test(text)
            ? 'editor'
            : /Reasoning/i.test(text)
              ? 'reason'
              : 'harvest'
    const zusatz = rolle === 'crosscheck' ? ',"verdict":"pass","findings":[]' : ''
    const contract = `CONTRACT:\n\`\`\`json\n{"role":"${rolle}","status":"complete","summary":"Benchmark-Stub","evidence":[]${zusatz}}\n\`\`\``
    antwort.writeHead(200, { 'content-type': 'application/json' })
    antwort.end(JSON.stringify({ choices: [{ message: { role: 'assistant', content: contract } }] }))
  })
})
await new Promise((fertig) => stub.listen(0, '127.0.0.1', fertig))
const port = stub.address().port

const temp = await mkdtemp(path.join(os.tmpdir(), 'wwa-bench-'))
await cp(path.join(ROOT, '.agents_factory'), path.join(temp, '.agents_factory'), {
  recursive: true,
  filter: (quelle) => !/[/\\](state|agent_result|inbox|keys|\.env|runtime\.lock)([/\\]|$)/.test(quelle),
})
await cp(path.join(ROOT, 'AGENTS.md'), path.join(temp, 'AGENTS.md'))
for (const marker of ['Status.0', 'Status.1', 'COMMIT.OK']) {
  try {
    await cp(path.join(ROOT, marker), path.join(temp, marker))
  } catch {
    // Status.1 und COMMIT.OK duerfen fehlen; der Lauf legt sie selbst an.
  }
}
const umgebung = {
  ...process.env,
  AGENT_BASE_URL: `http://127.0.0.1:${port}/v1`,
  AGENT_KEYS: 'nvapi-benchmark',
  AGENT_MODEL: 'benchmark-stub',
  AGENT_SYNC: '1',
  // Eine Wiederholung je Schritt wuerde die Call-Zahl verfaelschen; der Stub
  // antwortet deterministisch, also genau ein Versuch.
  AGENT_ROUNDS: '1',
  AGENT_STATE_DIR: path.join(temp, 'state-bench'),
}

const pipeline = path.join(temp, '.agents_factory', 'ci', 'pipeline.mjs')
const einmal = async (klein) => {
  await rm(path.join(temp, 'artifacts'), { recursive: true, force: true })
  await rm(path.join(temp, '.agents_factory', 'inbox'), { recursive: true, force: true })
  await rm(path.join(temp, '.agents_factory', 'agent_result'), { recursive: true, force: true })
  await rm(path.join(temp, '.agents_factory', 'runtime.lock'), { recursive: true, force: true })
  await mkdir(path.join(temp, '.agents_factory', 'inbox'), { recursive: true })
  await mkdir(path.join(temp, 'artifacts', 'agents', 'runs'), { recursive: true })
  // Der echte CLI-Pfad schreibt den Plan. Ein kuenstlicher Lock verhindert,
  // dass sendePlan den Daemon detached startet; danach laeuft der Daemon
  // foreground, damit die Wandzeit bis zum Ende messbar ist.
  await mkdir(path.join(temp, '.agents_factory', 'runtime.lock'), { recursive: true })
  await writeFile(path.join(temp, '.agents_factory', 'runtime.lock', 'pid.json'), `${JSON.stringify({ pid: process.pid, token: 'bench' })}\n`)
  const start = performance.now()
  const cli = await lauf(process.execPath, [pipeline, '--zyklus', 'Laufmessung', ...(klein ? ['--klein'] : [])], { cwd: temp, env: umgebung })
  assert.equal(cli.code, 0, `CLI exit ${cli.code}: ${cli.stderr.slice(0, 1000)}`)
  assert.match(cli.stdout, /DAEMON=laeuft/, 'CLI muss den vorgelegten Lock respektieren')
  await rm(path.join(temp, '.agents_factory', 'runtime.lock'), { recursive: true, force: true })
  stubAnfragen = 0
  const ergebnis = await lauf(process.execPath, [pipeline, '--daemon'], { cwd: temp, env: umgebung })
  const ms = performance.now() - start
  const plan = zyklusPlan('Laufmessung', klein, klein ? 'klein' : 'normal')
  return { ...ergebnis, ms, planJobs: plan.jobs.length, anfragen: stubAnfragen }
}

let fehlerfall = null
try {
  const runden = []
  for (let i = 0; i < 3; i += 1) {
    const normal = await einmal(false)
    assert.equal(normal.code, 0, `Normal-Lauf exit ${normal.code}: ${normal.stderr.slice(0, 1000)}`)
    assert.equal(normal.planJobs, 5)
    // Exakt: fuenf Planjobs plus automatischer Distill. Die Pruefung steht vor
    // dem Klein-Lauf, damit der Fehlerfall den Normal-Run im Temp-Root behaelt.
    assert.equal(normal.anfragen, 6, `Normalmodus muss genau 6 Modellaufrufe machen (normal=${normal.anfragen})`)
    const klein = await einmal(true)
    assert.equal(klein.code, 0, `Klein-Lauf exit ${klein.code}: ${klein.stderr.slice(0, 1000)}`)
    assert.equal(klein.planJobs, 2)
    assert.equal(klein.anfragen, 3, `--klein muss genau 3 Modellaufrufe machen (klein=${klein.anfragen})`)
    runden.push({ normal, klein })
  }
  const median = (zahlen) => [...zahlen].sort((a, b) => a - b)[Math.floor(zahlen.length / 2)]
  const normalMs = runden.map((r) => r.normal.ms)
  const kleinMs = runden.map((r) => r.klein.ms)
  console.log(`LAUF normal_plan=5 normal_calls=${runden.map((r) => r.normal.anfragen).join(',')} normal_ms=${normalMs.map((n) => n.toFixed(0)).join(',')} normal_median=${median(normalMs).toFixed(0)}`)
  console.log(`LAUF klein_plan=2 klein_calls=${runden.map((r) => r.klein.anfragen).join(',')} klein_ms=${kleinMs.map((n) => n.toFixed(0)).join(',')} klein_median=${median(kleinMs).toFixed(0)}`)
  console.log('LAUF PASS: echter --klein-CLI-Pfad, isolierter Daemon-Lauf mit Modell-Stub, kein Produktions-State')
} catch (fehler) {
  fehlerfall = fehler
  throw fehler
} finally {
  stub.close()
  // Ein Fehlschlag behaelt Root und Diagnose: die naechste Iteration soll
  // nicht wieder blind sein. KEEP_BENCH=1 erzwingt das auch bei Erfolg.
  if (fehlerfall) {
    console.error(`LAUF-FEHLER: ${fehlerfall.message}`)
    console.error(`LAUF-TEMP=${temp}`)
  }
  if (process.env.KEEP_BENCH === '1' || fehlerfall) console.log(`BENCH_TEMP=${temp}`)
  else await rm(temp, { recursive: true, force: true })
}
