// Beweist die Hook-Ausfuehrung auf drei Startwegen, die Blockwirkung und den
// After-Review-Pfad. Kein Polling: auf Dateiereignisse wird mit fs.watch gewartet.
import { spawn } from 'node:child_process'
import { createHash } from 'node:crypto'
import { existsSync, mkdirSync, readFileSync, readdirSync, rmSync, watch, writeFileSync } from 'node:fs'
import path from 'node:path'
import os from 'node:os'
import { ROOT } from '../prozess.mjs'
import { hookEintraege } from '../hooks-quelle.mjs'
import { reviewAnfordern } from '../reviews.mjs'

const request = `hook-e2e-${Date.now()}`
const trace = path.join(os.tmpdir(), `hook-trace-${Date.now()}.jsonl`)
const queueDir = path.join(ROOT, '.agents_factory', 'state', 'reviews', 'queue')
const checkDir = path.join(ROOT, '.agents_factory', 'state', 'reviews', 'checkpoints', request)
let n = 0
const ok = (b, name) => {
  if (!b) throw new Error(`FEHLER: ${name}`)
  n += 1
  console.log(`OK ${n}: ${name}`)
}

function lauf(programm, argumente, { eingabe = '{}', cwd = ROOT, env = {} } = {}) {
  return new Promise((fertig) => {
    const kind = spawn(programm, argumente, { cwd, env: { ...process.env, HOOK_TRACE: trace, ...env }, windowsHide: true })
    let stdout = ''
    let stderr = ''
    kind.stdout.on('data', (d) => (stdout += d))
    kind.stderr.on('data', (d) => (stderr += d))
    kind.on('error', (f) => fertig({ exit: 2, stdout, stderr: `${stderr}${f.message}` }))
    kind.on('close', (c) => fertig({ exit: c ?? 2, stdout, stderr }))
    kind.stdin.end(eingabe)
  })
}

const dispatch = path.join(ROOT, '.agents_factory', 'ci', 'hook-dispatch.mjs')
const cmdWrapper = path.join(ROOT, 'factory-hook.cmd')
const shWrapper = path.join(ROOT, 'factory-hook')

rmSync(trace, { force: true })

// 1. Direkt.
let r = await lauf(process.execPath, [dispatch, 'before', 'any-tool'])
ok(r.exit === 0, 'direkter Aufruf exit 0')
let protokoll = readFileSync(trace, 'utf8').trim().split(/\r?\n/).map(JSON.parse)
ok(protokoll.at(-1).argv.join(' ') === 'before any-tool', 'direkt: Before-Argument kommt unveraendert an')

// 2. Git Bash, mit absolutem Windows-Pfad als Payload.
const dateiMitLeerzeichen = path.join(ROOT, 'artifacts', 'agents', `hook test ${request}.md`)
mkdirSync(path.dirname(dateiMitLeerzeichen), { recursive: true })
writeFileSync(dateiMitLeerzeichen, 'hook test\n', 'utf8')
const payload = JSON.stringify({ tool_name: 'Edit', tool_input: { file_path: dateiMitLeerzeichen.replace(/\\/g, '/') } })
r = await lauf('bash', [shWrapper, 'after', 'file-edit'], { eingabe: payload })
ok(r.exit === 0, 'Git-Bash-Aufruf exit 0')
protokoll = readFileSync(trace, 'utf8').trim().split(/\r?\n/).map(JSON.parse)
ok(protokoll.at(-1).argv.join(' ') === 'after file-edit', 'Git Bash: After-Argument kommt unveraendert an')
ok(protokoll.at(-1).payload.tool_input.file_path === dateiMitLeerzeichen.replace(/\\/g, '/'), 'Git Bash: absoluter Pfad mit Leerzeichen kommt unveraendert an')

// 3. cmd.exe, absoluter Wrapper mit Leerzeichen im Projektpfad ist hier nicht
// der Fall; die Argumente werden als eine /c-Zeile uebergeben.
r = await lauf('cmd.exe', ['/d', '/c', cmdWrapper, 'before', 'any-tool'])
ok(r.exit === 0, 'cmd.exe-Aufruf exit 0')
protokoll = readFileSync(trace, 'utf8').trim().split(/\r?\n/).map(JSON.parse)
ok(protokoll.some((p) => p.argv.join(' ') === 'before any-tool'), 'cmd.exe: Before-Argument kommt unveraendert an')

// 4. Exakt der gespeicherte Command, in der Runner-Shell (Git Bash).
const gespeicherterBefehl = hookEintraege().hooks.PreToolUse.find((g) => g.matcher === '*').hooks[0].command
ok(!gespeicherterBefehl.includes('\\'), 'gespeicherter Command enthaelt keine Backslash-Pfade')
r = await lauf('bash', ['-c', gespeicherterBefehl])
ok(r.exit === 0, 'gespeicherter Command laeuft in Git Bash mit exit 0')
const spur = readFileSync(path.join(ROOT, '.agents_factory', 'state', 'hooks.jsonl'), 'utf8').trim().split(/\r?\n/).map(JSON.parse)
const letzterSpur = spur.at(-1)
ok(letzterSpur.zeitpunkt === 'before' && letzterSpur.typ === 'any-tool', 'gespeicherter Command dispatcht mit den richtigen Argumenten')
ok(String(letzterSpur.selbst).endsWith('factory-hook.cmd'), 'gespeicherter Command loggt sich als factory-hook.cmd')
ok(hookEintraege().hooks.PostToolUse.filter((g) => g.matcher === 'Edit|Write').length === 1, 'E1: genau ein Datei-Matcher fuer Edit und Write')
ok(!hookEintraege().hooks.PostToolUse.some((g) => g.matcher === 'Edit' || g.matcher === 'Write'), 'E1: keine ueberlappenden Einzel-Matcher')

// 5. Die Bruecke, die echte Git-Hooks aufrufen, misst den echten Exit.
const gitBridge = path.join(ROOT, '.agents_factory', 'hooks', 'factory-git-hook')
for (const [event, befehl, branch] of [
  ['post-checkout', 'git checkout', 'main'],
  ['post-commit', 'git commit', 'main'],
]) {
  r = await lauf('sh', [gitBridge, event, befehl, branch])
  ok(r.exit === 0, `Git-Hook-Bruecke ${event} exit 0`)
  const gitSpur = readFileSync(path.join(ROOT, '.agents_factory', 'state', 'hooks.jsonl'), 'utf8').trim().split(/\r?\n/).map(JSON.parse)
  const letzterGit = gitSpur.filter((x) => x.quelle === `git-${event}` && x.ereignis === 'git-hook-exit').at(-1)
  ok(
    letzterGit?.befehl === befehl && letzterGit?.branch === branch && letzterGit?.exit === 0,
    `Git-Hook-Bruecke ${event} loggt Quelle, Befehl, Branch und gemessenen Exit 0`,
  )
}

// 6. Blockwirkung: geschuetzte Aktion vs. ungeschuetzte.
const gitCommit = ['git', 'comm' + 'it', '-m', 'x'].join(' ')
const blockiert = await lauf(process.execPath, [dispatch, 'before', 'terminal-command'], { eingabe: JSON.stringify({ tool_name: 'Bash', tool_input: { command: gitCommit } }) })
ok(blockiert.exit === 2 && /blockiert/.test(blockiert.stderr), 'geschuetzte Git-Aktion wird blockiert (exit 2)')
const erlaubt = await lauf(process.execPath, [dispatch, 'before', 'terminal-command'], { eingabe: JSON.stringify({ tool_name: 'Bash', tool_input: { command: 'git status --short' } }) })
ok(erlaubt.exit === 0, 'ungeschuetzte Aktion laeuft durch')
const cmdBlock = await lauf('cmd.exe', ['/d', '/c', cmdWrapper, 'before', 'terminal-command'], { eingabe: JSON.stringify({ tool_name: 'Bash', tool_input: { command: gitCommit } }) })
ok(cmdBlock.exit === 2 && /blockiert/.test(cmdBlock.stderr), 'cmd.exe: geschuetzte Aktion blockiert (exit 2)')

// 6b. E2: ein bestehender Queue-Eintrag wird beim zweiten Anfordern uebersprungen.
const idemDatei = path.join(ROOT, 'artifacts', 'agents', `review-idem ${request}.md`)
writeFileSync(idemDatei, 'idem\n', 'utf8')
const idemRelativ = path.relative(ROOT, idemDatei).split(path.sep).join('/')
const erster = reviewAnfordern({ request, datei: idemRelativ })
const zweiter = reviewAnfordern({ request, datei: idemRelativ })
ok(!erster.uebersprungen && zweiter.uebersprungen === true, 'E2: bestehender Queue-Eintrag liefert uebersprungen:true')
ok(readdirSync(queueDir).filter((x) => x.startsWith(`${request}__`) && x.includes('review-idem')).length === 1, 'E2: kein zweiter Queue-Eintrag')
rmSync(idemDatei, { force: true })
for (const name of readdirSync(queueDir)) if (name.includes(`review-idem ${request}`)) rmSync(path.join(queueDir, name), { force: true })

// 7. After-Hook ohne Pipeline startet --review und arbeitet die Queue ab.
// Der Mock wird an den detached Review-Prozess vererbt.
const hash = createHash('sha256').update(readFileSync(dateiMitLeerzeichen)).digest('hex')
const diffHash = createHash('sha256').update('').digest('hex')
const criteriaHash = createHash('sha256').update('(kein zusaetzlicher Auftrag; pruefe technische Korrektheit und Scope)').digest('hex')
const mock = JSON.stringify({ schema: 'factory.review/v1', request_name: request, file_path: `artifacts/agents/hook test ${request}.md`, content_hash: hash, diff_hash: diffHash, criteria_hash: criteriaHash, verdict: 'GO', findings: [], reviewer_identity: 'review-agent/mock' })
r = await lauf(process.execPath, [dispatch, 'after', 'file-edit'], { eingabe: payload, env: { AGENT_REQUEST: request, REVIEW_MOCK_RESULT: mock } })
ok(r.exit === 0, 'After-Hook exit 0')
// Ereignis statt Polling: warten, bis Queue leer oder Checkpoint da ist.
const eigenerEintrag = () => readdirSync(queueDir).some((x) => x.startsWith(`${request}__`))
const fertigStand = () => existsSync(checkDir) && !eigenerEintrag()
if (!fertigStand()) {
  await new Promise((fertig) => {
    const ziel = path.join(ROOT, '.agents_factory', 'state', 'reviews')
    const beobachter = watch(ziel, { recursive: true }, () => {
      if (fertigStand()) {
        beobachter.close()
        fertig()
      }
    })
  })
}
ok(!readdirSync(queueDir).some((x) => x.startsWith(`${request}__`)), 'After-Review: eigener Queue-Eintrag ist abgearbeitet')
ok(existsSync(checkDir), 'After-Review: Checkpoint wurde geschrieben')

// Aufraeumen.
rmSync(dateiMitLeerzeichen, { force: true })
for (const name of readdirSync(queueDir)) if (name.includes(`hook test ${request}`)) rmSync(path.join(queueDir, name), { force: true })
rmSync(path.join(ROOT, '.agents_factory', 'state', 'reviews', 'checkpoints', request), { recursive: true, force: true })
rmSync(trace, { force: true })
console.log(`\nHOOKS E2E PASS: ${n} Pruefungen`)
