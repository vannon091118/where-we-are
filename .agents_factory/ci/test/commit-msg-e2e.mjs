// E2E fuer den commit-msg-Hook in einem temporaeren Repository.
// Prueft die echte Datei, nicht eine Kopie der Logik.
import { execFileSync, spawnSync } from 'node:child_process'
import { chmodSync, mkdirSync, mkdtempSync, rmSync, writeFileSync } from 'node:fs'
import { tmpdir } from 'node:os'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../../..')
const QUELLE = path.join(ROOT, '.agents_factory', 'hooks', 'commit-msg')
const SOLL_NAME = 'VANNON091118'
const SOLL_MAIL = 'vannon091118@users.noreply.github.com'
const GUELTIG = 'Betreff\n\nWas geaendert wurde.\nWarum es geaendert wurde.\n'

if (spawnSync('sh', ['-c', 'exit 0']).status !== 0) {
  console.log('SKIP commit-msg-e2e: keine POSIX-Shell')
  process.exit(0)
}

const tmp = mkdtempSync(path.join(tmpdir(), 'commit-msg-'))
const env = { ...process.env, HOME: tmp, GIT_CONFIG_GLOBAL: '/dev/null', GIT_CONFIG_SYSTEM: '/dev/null' }
for (const key of Object.keys(env)) if (key.startsWith('GIT_') && !key.startsWith('GIT_CONFIG_')) delete env[key]

const git = (...args) => execFileSync('git', args, { cwd: tmp, env, stdio: 'ignore' })
git('init', '-q')
git('config', 'user.name', SOLL_NAME)
git('config', 'user.email', SOLL_MAIL)
mkdirSync(path.join(tmp, '.agents_factory', 'hooks'), { recursive: true })
execFileSync('cp', [QUELLE, path.join(tmp, '.agents_factory', 'hooks', 'commit-msg')])
chmodSync(path.join(tmp, '.agents_factory', 'hooks', 'commit-msg'), 0o755)

function exitCode(text, extra = {}) {
  const datei = path.join(tmp, 'message.txt')
  writeFileSync(datei, text)
  return spawnSync('sh', [path.join(tmp, '.agents_factory', 'hooks', 'commit-msg'), datei], {
    cwd: tmp,
    env: { ...env, ...extra },
    encoding: 'utf8',
  }).status
}

const faelle = [
  ['gueltig', GUELTIG, 0],
  ['ohne Body', 'Betreff\n', 1],
  ['eine Body-Zeile', 'Betreff\n\nnur eine Zeile\n', 1],
  ['verbotene Zeile', `${GUELTIG}Co-Authored-By: X <x@example.org>\n`, 1],
  ['Merge', "Merge branch 'main' into feature\n", 0],
  ['fremde Identitaet', GUELTIG, 1, { GIT_AUTHOR_NAME: 'Claude Code' }],
]

let fehler = 0
for (const [name, text, soll, extra] of faelle) {
  const ist = exitCode(text, extra)
  if (ist !== soll) {
    console.error(`FEHLER ${name}: Exit ${ist}, erwartet ${soll}`)
    fehler = 1
  } else {
    console.log(`OK ${name}: Exit ${ist}`)
  }
}
rmSync(tmp, { recursive: true, force: true })
process.exit(fehler)
