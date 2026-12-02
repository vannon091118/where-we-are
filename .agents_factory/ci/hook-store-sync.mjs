// Synchronisiert den echten Freebuff-Store (~/.agents/hooks.json) auf die
// kanonische Quelle: absolute Wrapper-Pfade mit Forward-Slashes, RTK- und
// fremde Eintraege bleiben unveraendert. Mit --check wird nur verglichen.
import { copyFileSync, readFileSync, renameSync, writeFileSync } from 'node:fs'
import os from 'node:os'
import path from 'node:path'
import { hookBytes, hookDateien, hookEintraege, istFactoryCommand, ROOT, schreibeHooks } from './hooks-quelle.mjs'

const store = path.join(os.homedir(), '.agents', 'hooks.json')
const pruefen = process.argv.includes('--check')
const ohneKonfigurationen = process.argv.includes('--no-config')
const vorher = JSON.parse(readFileSync(store, 'utf8'))

// Alle Phasen erhalten; nur Factory-Hooks werden entfernt, fremde Hooks in
// derselben Gruppe bleiben stehen.
const hooks = {}
for (const [phase, gruppen] of Object.entries(vorher.hooks ?? {})) {
  const behalten = (Array.isArray(gruppen) ? gruppen : [])
    .map((gruppe) => ({ ...gruppe, hooks: (gruppe.hooks ?? []).filter((h) => !istFactoryCommand(h.command)) }))
    .filter((gruppe) => gruppe.hooks.length)
  if (behalten.length) hooks[phase] = behalten
}
const fabrik = hookEintraege()
for (const phase of ['PreToolUse', 'PostToolUse']) {
  hooks[phase] ??= []
  hooks[phase].push(...fabrik.hooks[phase])
}

const neu = `${JSON.stringify({ ...vorher, hooks }, null, 2)}\n`
const alt = readFileSync(store, 'utf8')
if (pruefen) {
  const abweichungen = []
  if (neu !== alt) abweichungen.push(store)
  if (!ohneKonfigurationen) {
    for (const datei of hookDateien) {
      let inhalt = ''
      try {
        inhalt = readFileSync(path.join(ROOT, datei), 'utf8')
      } catch {
        // Fehlende Datei ist eine Abweichung, kein Absturz.
      }
      if (inhalt !== hookBytes()) abweichungen.push(datei)
    }
  }
  if (abweichungen.length) {
    console.error(`STORE/KONFIG veraltet: ${abweichungen.join(', ')}. Reparieren: node .agents_factory/ci/hook-store-sync.mjs`)
    process.exit(1)
  }
  console.log(
    `STORE ${store}: aktuell${ohneKonfigurationen ? '' : `; ${hookDateien.length} Repo-Konfigurationen aktuell`}`,
  )
  process.exit(0)
}

copyFileSync(store, `${store}.bak-sync`)
const tempStore = `${store}.tmp-${process.pid}`
writeFileSync(tempStore, neu, 'utf8')
renameSync(tempStore, store)
if (!ohneKonfigurationen) schreibeHooks()
const alle = Object.values(hooks).flat().flatMap((g) => g.hooks)
console.log(
  `STORE ${store}: ${alle.length} Eintraege, ${alle.filter((h) => String(h.command).startsWith('rtk ')).length} RTK, ` +
    `${alle.filter((h) => istFactoryCommand(h.command)).length} Factory`,
)
