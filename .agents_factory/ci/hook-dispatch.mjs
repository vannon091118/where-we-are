// factory-hook: einziger Einstieg fuer die nativen Hooks.
// Aufruf: factory-hook before|after <any-tool|terminal-command|file-change|
//          file-edit|file-write|file-read|other>
// Claude-/Freebuff-Payload kommt als JSON von stdin, Exit 2 blockiert.
// Die Hooks sind ein mechanischer Riegel, keine Sicherheitsgrenze.
import { appendFileSync, existsSync, mkdirSync, readFileSync, statSync } from 'node:fs'
import { execFileSync } from 'node:child_process'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { pruefeFreigabe } from './checkpoint.mjs'
import { STATE_BASIS, aktuellerRequest, blockerAktualisieren, blockerPruefen, freigabePruefen, offeneBlocker, reviewAnfordern } from './reviews.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
const SPUR = path.join(STATE_BASIS, 'hooks.jsonl')
const LOCK = path.join(ROOT, '.agents_factory', 'runtime.lock', 'pid.json')
const TYPEN = new Set(['all', 'any-tool', 'terminal-command', 'file-change', 'file-edit', 'file-write', 'file-read', 'other'])

const [zeitpunkt, typ] = process.argv.slice(2)
if ((zeitpunkt !== 'before' && zeitpunkt !== 'after') || !TYPEN.has(typ)) {
  process.stderr.write('HOOK: Aufruf factory-hook before|after <typ>\n')
  process.exit(2)
}

function liesEingabe() {
  try {
    return JSON.parse(readFileSync(0, 'utf8') || '{}')
  } catch {
    return null
  }
}

function protokolliere(eintrag) {
  try {
    mkdirSync(path.dirname(SPUR), { recursive: true })
    appendFileSync(
      SPUR,
      `${JSON.stringify({
        zeit: new Date().toISOString(),
        zeitpunkt,
        typ,
        selbst: process.env.FACTORY_HOOK_SELBST ?? null,
        quelle: process.env.FACTORY_HOOK_QUELLE ?? undefined,
        ...eintrag,
      })}\n`,
      'utf8',
    )
  } catch {
    // Protokollfehler blockiert nicht.
  }
}

const payload = liesEingabe()
// Optionales Ausfuehrungsprotokoll fuer den Nachweis der drei Startwege.
if (process.env.HOOK_TRACE) {
  try {
    mkdirSync(path.dirname(process.env.HOOK_TRACE), { recursive: true })
    appendFileSync(process.env.HOOK_TRACE,       `${JSON.stringify({ pid: process.pid, argv: process.argv.slice(2), cwd: process.cwd(), envRequest: process.env.AGENT_REQUEST ?? null, payload })}\n`, 'utf8')
  } catch {
    // Protokoll ist Beweis, keine Pflicht.
  }
}
if (!payload) {
  protokolliere({ ereignis: 'unlesbar' })
  process.exit(0)
}

const werkzeug = String(payload.tool_name ?? '')
const eingabe = payload.tool_input ?? {}
// Ohne aktiven Request bleibt der Kontext 'unassigned'; nie 'main'.
const request = aktuellerRequest() ?? 'unassigned'

function ziel(toolInput) {
  const roh = toolInput.file_path ?? toolInput.path ?? toolInput.notebook_path ?? ''
  if (!roh) return ''
  return path.isAbsolute(roh) ? path.resolve(roh) : path.resolve(ROOT, roh)
}

function laufAktiv() {
  try {
    const { pid } = JSON.parse(readFileSync(LOCK, 'utf8'))
    process.kill(pid, 0)
    return true
  } catch {
    return false
  }
}

function gitAktion(command) {
  const text = String(command ?? '')
  for (const art of ['commit', 'push', 'merge']) {
    if (new RegExp(`\\bgit\\s+(-[^\\s]+\\s+)*${art}\\b`).test(text)) return art
  }
  return ''
}

function geaenderteDateien() {
  try {
    const aus = execFileSync('git', ['status', '--porcelain'], { cwd: ROOT, encoding: 'utf8' })
    return aus
      .split(/\r?\n/)
      .filter((z) => z.trim())
      .map((z) => z.slice(3).trim().replace(/^"|"$/g, ''))
      .filter((p) => !p.includes(' -> '))
      .filter((p) => {
        try {
          return statSync(path.resolve(ROOT, p)).isFile()
        } catch {
          return false
        }
      })
  } catch {
    return []
  }
}

function klassifiziere(t) {
  const terminal = t === 'terminal-command' || (t === 'all' && werkzeug === 'Bash')
  const datei =
    t === 'file-change' ||
    t === 'file-edit' ||
    t === 'file-write' ||
    (t === 'all' && ['Write', 'Edit', 'MultiEdit', 'NotebookEdit'].includes(werkzeug))
  return { terminal, datei, other: t === 'other' || (t === 'all' && !terminal && !datei) }
}

function before() {
  // Erfuellte Blocker (neuer GO + abgehakter TODO) werden vor jeder Pruefung
  // geschlossen; sonst bliebe das Repository trotz erledigter Korrektur zu.
  blockerAktualisieren()
  const { terminal: istTerminal, datei: istDatei, other: istOther } = klassifiziere(typ)
  if (istTerminal) {
    const art = gitAktion(eingabe.command)
    if (!art) return 0
    const alt = pruefeFreigabe()
    if (!alt.ok) {
      process.stderr.write(`HOOK: git ${art} blockiert - ${alt.grund}. Bericht quittieren: node .agents_factory/ci/pipeline.mjs --resume\n`)
      protokolliere({ ereignis: 'git-sperre', art, blockiert: true, grund: alt.grund })
      return 2
    }
    const reviews = freigabePruefen(request, geaenderteDateien())
    if (!reviews.ok) {
      const liste = reviews.fehlend.map((f) => `${f.datei}: ${f.grund}`).join('; ')
      process.stderr.write(`HOOK: git ${art} blockiert - Review fehlt oder NO_GO: ${liste}.\n`)
      process.stderr.write('HOOK: Offene Reviews verarbeiten: node .agents_factory/ci/pipeline.mjs --review\n')
      protokolliere({ ereignis: 'review-sperre', art, blockiert: true, fehlend: reviews.fehlend })
      return 2
    }
    return 0
  }

  if (istDatei) {
    const zielPfad = ziel(eingabe)
    const relativ = zielPfad ? path.relative(ROOT, zielPfad).split(path.sep).join('/') : ''
    if (relativ.split('/')[0] === '.agents_factory' && laufAktiv()) {
      process.stderr.write(`HOOK: Schreibzugriff auf ${relativ} blockiert - ein Pipeline-Lauf ist aktiv.\n`)
      protokolliere({ ereignis: 'runtime-schutz', blockiert: true, datei: relativ })
      return 2
    }
    return 0
  }

  if (istOther) {
    // spawn_agents startet Reviewer und darf nie an einem Blocker scheitern.
    if (werkzeug === 'spawn_agents') return 0
    // Geschuetzte Abschluss-/Handoff-Aktionen pruefen ihren konkreten Zweck.
    const aktion = String(eingabe.aktion ?? eingabe.action ?? eingabe.zweck ?? '').toLowerCase()
    if (!['finalisierung', 'handoff', 'abschluss', 'release'].includes(aktion)) return 0
    const blocker = offeneBlocker(request).filter((b) => !blockerPruefen(b).frei)
    if (blocker.length) {
      process.stderr.write(`HOOK: ${aktion} blockiert - offene Review-Blocker: ${blocker.map((b) => b.id).join(', ')}.\n`)
      protokolliere({ ereignis: 'blocker-sperre', aktion, blockiert: true, blocker: blocker.map((b) => b.id) })
      return 2
    }
  }

  return 0
}

function after() {
  const { datei: istDatei } = klassifiziere(typ)
  if (istDatei) {
    const datei = ziel(eingabe)
    const relativ = datei ? path.relative(ROOT, datei).split(path.sep).join('/') : ''
    if (relativ && existsSync(datei) && !relativ.startsWith('.agents_factory/state/')) {
      const anfrage = reviewAnfordern({ request, datei: relativ, rolle: 'main' })
      protokolliere({ ereignis: 'review', datei: relativ, hash: anfrage.hash, uebersprungen: Boolean(anfrage.uebersprungen) })
      // E2: Der After-Hook sammelt nur. Den Pruefprozess startet ausschliesslich
      // `pipeline --review` oder der Scheduler, nie der Edit-Hook.
      return 0
    }
    return 0
  }

  const ergebnis = payload.tool_response ?? payload.tool_result ?? null
  const exit = ergebnis && typeof ergebnis === 'object' ? ergebnis.exit_code ?? ergebnis.exit ?? null : null
  const befehl = typ === 'terminal-command' || (typ === 'all' && werkzeug === 'Bash') ? String(eingabe.command ?? '') : undefined
  const branch = typeof payload.branch === 'string' ? payload.branch : undefined
  protokolliere({ werkzeug, befehl, branch, datei: ziel(eingabe) || undefined, exit })
  return 0
}

const code = zeitpunkt === 'before' ? before() : after()
protokolliere({ ereignis: zeitpunkt === 'before' ? 'geprueft' : 'erfasst', werkzeug, blockiert: code === 2 })
process.exit(code)
