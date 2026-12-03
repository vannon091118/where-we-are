// Pruefung von Store, Repo-Konfiguration und isoliertem Sync. Der Sync-Test
// nutzt ein temporaeres Home und --no-config; die echten Repo-Dateien werden
// dabei nicht angefasst. Der Ausfuehrungstest bleibt getrennt.
import { mkdirSync, mkdtempSync, readFileSync, rmSync, writeFileSync } from 'node:fs'
import { spawnSync } from 'node:child_process'
import os from 'node:os'
import path from 'node:path'
import { hookBytes, hookDateien, hookEintraege, istFactoryCommand, schreibeHooks, WRAPPER } from '../hooks-quelle.mjs'
import { ROOT } from '../prozess.mjs'

let n = 0
const ok = (b, name) => {
  if (!b) throw new Error(`FEHLER: ${name}`)
  n += 1
  console.log(`OK ${n}: ${name}`)
}

const store = JSON.parse(readFileSync(path.join(os.homedir(), '.agents', 'hooks.json'), 'utf8'))
const storeHooks = Object.values(store.hooks ?? {}).flat().flatMap((g) => g.hooks ?? [])
const erwartetHooks = Object.values(hookEintraege().hooks).flat().flatMap((g) => g.hooks ?? [])
const fabrik = storeHooks.filter((h) => istFactoryCommand(h.command))
const storePaare = Object.values(store.hooks ?? {})
  .flat()
  .flatMap((g) => (g.hooks ?? []).filter((h) => istFactoryCommand(h.command)).map((h) => `${g.matcher}|${h.command}`))
const erwartetPaare = Object.values(hookEintraege().hooks)
  .flat()
  .flatMap((g) => (g.hooks ?? []).map((h) => `${g.matcher}|${h.command}`))
ok(fabrik.length === erwartetHooks.length, 'Store: Factory-Hooks vollstaendig')
ok(JSON.stringify(storePaare) === JSON.stringify(erwartetPaare), 'Store: Matcher und Commands entsprechen der Quelle')
ok(fabrik.every((h) => !String(h.command).includes('\\')), 'Store: keine Backslash-Pfade')
ok(fabrik.every((h) => String(h.command).startsWith(WRAPPER)), 'Store: Wrapper entspricht der kanonischen Quelle')
ok(fabrik.every((h) => /^[A-Za-z]:\//.test(String(h.command))), 'Store: alle Factory-Commands absolut')
const rtk = storeHooks.filter((h) => String(h.command).startsWith('rtk ')).map((h) => h.command)
ok(JSON.stringify(rtk) === JSON.stringify(['rtk hook claude', 'rtk hook codex']), 'Store: 2 RTK-Commands unveraendert')

const dateien = hookDateien
const inhalte = dateien.map((d) => readFileSync(path.join(ROOT, d), 'utf8'))
ok(inhalte[0] === hookBytes(), 'Repo: dedizierte Hook-Datei entspricht der Quelle')
const konfig = JSON.parse(inhalte[0])
const hooks = Object.values(konfig.hooks ?? {}).flat().flatMap((g) => g.hooks ?? [])
ok(
  hooks.length === erwartetHooks.length &&
    hooks.every((h) => /^[A-Za-z]:\//.test(String(h.command)) && !String(h.command).includes('\\')),
  'Repo: alle Commands absolut und ohne Backslashes',
)
ok(hooks.every((h) => h.timeout === undefined), 'Repo: kein Timeout')
ok(
  inhalte.every((x) => {
    const h = Object.values(JSON.parse(x).hooks ?? {}).flat().flatMap((g) => g.hooks ?? [])
    return JSON.stringify(h) === JSON.stringify(erwartetHooks)
  }),
  'Repo: alle Konfigurationen enthalten dieselben Hooks',
)

// 12. Store-Sync isoliert: fremde Phasen und RTK bleiben, Factory wird ersetzt.
const tmp = mkdtempSync(path.join(os.tmpdir(), 'hook-store-'))
const tmpStore = path.join(tmp, '.agents', 'hooks.json')
mkdirSync(path.dirname(tmpStore), { recursive: true })
const seed = {
  hooks: {
    PreToolUse: [
      { matcher: 'Bash', hooks: [{ type: 'command', command: 'rtk hook claude' }] },
      { matcher: 'Read', hooks: [{ type: 'command', command: 'fremd pre' }] },
      {
        matcher: 'Bash',
        hooks: [
          { type: 'command', command: 'gemischt fremd' },
          { type: 'command', command: 'C:\\old\\factory-hook.cmd before any-tool' },
        ],
      },
      { matcher: '*', hooks: [{ type: 'command', command: 'C:\\old\\factory-hook.cmd before any-tool' }] },
    ],
    PostToolUse: [
      { matcher: 'Bash', hooks: [{ type: 'command', command: 'rtk hook codex' }] },
      { matcher: '*', hooks: [{ type: 'command', command: 'C:\\old\\factory-hook.cmd after any-tool' }] },
    ],
    Notification: [{ matcher: '*', hooks: [{ type: 'command', command: 'fremd notification' }] }],
  },
}
writeFileSync(tmpStore, `${JSON.stringify(seed, null, 2)}\n`, 'utf8')
const sync = path.join(ROOT, '.agents_factory', 'ci', 'hook-store-sync.mjs')
const syncEnv = { ...process.env, USERPROFILE: tmp, HOME: tmp }
const syncLauf = (args = []) =>
  spawnSync(process.execPath, [sync, '--no-config', ...args], { cwd: ROOT, env: syncEnv, encoding: 'utf8' })
let lauf = syncLauf()
ok(lauf.status === 0, 'Sync isoliert: exit 0')
const nachSync = JSON.parse(readFileSync(tmpStore, 'utf8'))
const nachHooks = Object.values(nachSync.hooks).flat().flatMap((g) => g.hooks ?? [])
ok(nachSync.hooks.Notification?.[0]?.hooks?.[0]?.command === 'fremd notification', 'Sync: fremde Phase erhalten')
ok(
  JSON.stringify(nachHooks.filter((h) => String(h.command).startsWith('rtk ')).map((h) => h.command)) ===
    JSON.stringify(['rtk hook claude', 'rtk hook codex']),
  'Sync: RTK-Commands erhalten',
)
ok(!nachHooks.some((h) => String(h.command).includes('old')), 'Sync: alte Factory-Commands ersetzt')
ok(nachHooks.filter((h) => istFactoryCommand(h.command)).length === erwartetHooks.length, 'Sync: kanonische Factory-Commands')
const gemischt = nachSync.hooks.PreToolUse.find((g) => (g.hooks ?? []).some((h) => h.command === 'gemischt fremd'))
ok(
  gemischt?.hooks?.length === 1 && gemischt.hooks[0].command === 'gemischt fremd',
  'Sync: fremder Hook in gemischter Gruppe erhalten',
)
const ersterStand = readFileSync(tmpStore, 'utf8')
lauf = syncLauf()
ok(lauf.status === 0 && readFileSync(tmpStore, 'utf8') === ersterStand, 'Sync: idempotent')
lauf = syncLauf(['--check'])
ok(lauf.status === 0, 'Sync --check: exit 0')
rmSync(tmp, { recursive: true, force: true })

// Settings-Merge: fremde Schluessel und Hooks duerfen nicht verschwinden.
const tmpMerge = mkdtempSync(path.join(os.tmpdir(), 'hook-merge-'))
mkdirSync(path.join(tmpMerge, '.claude'), { recursive: true })
writeFileSync(
  path.join(tmpMerge, '.claude', 'settings.json'),
  `${JSON.stringify({ theme: 'dark', hooks: { Notification: [{ matcher: '*', hooks: [{ type: 'command', command: 'fremd notification' }] }] } }, null, 2)}\n`,
  'utf8',
)
schreibeHooks(WRAPPER, tmpMerge)
const gemischtKonfig = JSON.parse(readFileSync(path.join(tmpMerge, '.claude', 'settings.json'), 'utf8'))
const gemischtHooks = Object.values(gemischtKonfig.hooks ?? {}).flat().flatMap((g) => g.hooks ?? [])
ok(
  gemischtKonfig.theme === 'dark' &&
    gemischtHooks.some((h) => h.command === 'fremd notification') &&
    gemischtHooks.filter((h) => istFactoryCommand(h.command)).length === erwartetHooks.length,
  'Settings: fremde Einstellungen bleiben erhalten',
)
rmSync(tmpMerge, { recursive: true, force: true })

// 19. Die Graphify-Hooks tragen die Bruecke; ein Neuinstall kann sie entfernen.
const bridgeHooks = ['.agents_factory/hooks/post-checkout', '.agents_factory/hooks/post-commit']
ok(
  bridgeHooks.every((datei) => readFileSync(path.join(ROOT, datei), 'utf8').includes('werkbank-factory-hook-start')),
  'Git-Hooks: Factory-Bruecke installiert',
)

console.log(`\nHOOK CONFIG PASS: ${n} Pruefungen`)
