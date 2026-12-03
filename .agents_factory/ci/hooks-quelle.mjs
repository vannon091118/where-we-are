// Kanonische Hook-Quelle. Alle Hook-Dateien werden hieraus erzeugt; keine
// Datei wird mehr unabhaengig von Hand gepflegt.
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

export const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
export const istFactoryCommand = (command) => String(command).includes('factory-hook.cmd')

// Der Runner startet Hooks in Git Bash. Backslashes werden dort als Escape
// interpretiert (`C:\\...` -> `C:Users...`), deshalb immer Forward-Slashes.
// Nur Pfade mit Shell-Metazeichen werden geklammert; der normale Repo-Pfad
// bleibt ein einzelnes, unquotes Argument.
export function normalisiereWrapper(wert) {
  const roh = String(wert ?? '')
    .trim()
    .replace(/^"(.*)"$/, '$1')
    .replace(/\\/g, '/')
  if (!roh) return ''
  return /^[A-Za-z0-9_:/.-]+$/.test(roh) ? roh : `"${roh.replace(/"/g, '\\"')}"`
}

// Absoluter Wrapper: funktioniert ohne PATH-Abhaengigkeit in cmd und der App.
export const WRAPPER = normalisiereWrapper(process.env.HOOK_WRAPPER || path.join(ROOT, 'factory-hook.cmd'))

// Eine Gruppe pro Phase. Der Dispatcher entscheidet anhand des Payloads, ob
// ein Bash-, Datei- oder sonstiger Aufruf vorliegt. Das Harness startet fuer
// PreToolUse und PostToolUse je einen Prozess; mehr Gruppen wuerden pro Edit
// nur zusaetzliche Prozesse starten.
const TYPEN = [['all', '*']]

export function hookEintraege(wrapper = WRAPPER) {
  const befehlWrapper = normalisiereWrapper(wrapper)
  const hooks = { PreToolUse: [], PostToolUse: [] }
  for (const phase of ['PreToolUse', 'PostToolUse']) {
    for (const [typ, matcher] of TYPEN) {
      hooks[phase].push({
        matcher,
        hooks: [{ type: 'command', command: `${befehlWrapper} ${phase === 'PreToolUse' ? 'before' : 'after'} ${typ}` }],
      })
    }
  }
  return { hooks }
}

export const hookBytes = (wrapper = WRAPPER) => `${JSON.stringify(hookEintraege(wrapper), null, 2)}\n`

export const hookDateien = ['.agents/hooks/freebuff-hooks.json', '.agents/.claude/settings.local.json', '.claude/settings.json']

// Settings-Dateien enthalten mehr als Hooks. Nur die Factory-Gruppen ersetzen,
// fremde Phasen, Matcher und Hooks unangetastet lassen.
function mergeHooks(voll, wrapper) {
  const neu = hookEintraege(wrapper)
  if (!existsSync(voll)) return neu
  let alt
  try {
    alt = JSON.parse(readFileSync(voll, 'utf8'))
  } catch (fehler) {
    throw new Error(`Hook-Konfiguration unlesbar (${path.basename(voll)}): ${fehler.message}`)
  }
  const altHooks = alt.hooks && typeof alt.hooks === 'object' ? alt.hooks : {}
  const mischen = (phase) => {
    const vorhanden = Array.isArray(altHooks[phase]) ? altHooks[phase] : []
    const fremd = vorhanden
      .map((gruppe) => ({
        ...gruppe,
        hooks: (Array.isArray(gruppe.hooks) ? gruppe.hooks : []).filter((h) => !istFactoryCommand(h.command)),
      }))
      .filter((gruppe) => gruppe.hooks.length > 0)
    return [...fremd, ...neu.hooks[phase]]
  }
  return { ...alt, hooks: { ...altHooks, PreToolUse: mischen('PreToolUse'), PostToolUse: mischen('PostToolUse') } }
}

export function schreibeHooks(wrapper = WRAPPER, root = ROOT) {
  for (const datei of hookDateien) {
    const voll = path.join(root, datei)
    mkdirSync(path.dirname(voll), { recursive: true })
    const inhalt = datei === '.agents/hooks/freebuff-hooks.json'
      ? hookBytes(wrapper)
      : `${JSON.stringify(mergeHooks(voll, wrapper), null, 2)}\n`
    writeFileSync(voll, inhalt, 'utf8')
  }
  return hookDateien
}

if (process.argv[1] && path.resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
  const dateien = schreibeHooks()
  console.log(`HOOKS geschrieben: ${dateien.join(', ')} (Wrapper: ${WRAPPER})`)
}
