// Slot B der Runtime: waehrend der Hauptauftrag laeuft, prueft dieser Lauf die
// Doku-Pfade und Markdown-Links. Er ist deterministisch, schnell und schreibt
// einen Bericht in den Run-Ordner. Kein Modell, kein Warten, kein Timeout.
import { readFileSync, readdirSync, statSync, existsSync, writeFileSync, mkdirSync } from 'node:fs'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
const ziel = process.argv[2]
if (!ziel) {
  console.log('BLOCK: Run-Ordner fehlt')
  process.exit(2)
}

const zielAbs = path.resolve(ROOT, ziel)
if (zielAbs !== ROOT && !zielAbs.startsWith(ROOT + path.sep)) {
  console.log('BLOCK: Run-Ordner ausserhalb des Repos')
  process.exit(2)
}
const modus = process.argv[3] === 'fallback' ? 'fallback' : 'hygiene'
const berichtDatei = path.join(zielAbs, 'nebenbahn', modus === 'fallback' ? 'fallback.md' : 'hygiene.md')
const befunde = []

function dateien(ordner, tiefe = 0) {
  if (tiefe > 4 || !existsSync(ordner)) return []
  const liste = []
  let namen
  try {
    namen = readdirSync(ordner)
  } catch {
    return []
  }
  for (const name of namen) {
    if (name.startsWith('.') || name === 'node_modules' || name === 'artifacts' || name === 'build') continue
    const voll = path.join(ordner, name)
    let info
    try {
      info = statSync(voll)
    } catch {
      continue
    }
    if (info.isDirectory()) liste.push(...dateien(voll, tiefe + 1))
    else if (name.endsWith('.md')) liste.push(voll)
  }
  return liste
}

function pruefeDatei(datei) {
  const text = readFileSync(datei, 'utf8')
  const relativ = path.relative(ROOT, datei).split(path.sep).join('/')
  if (relativ.startsWith('docs/changelog/')) return
  const links = [...text.matchAll(/\[[^\]]*\]\(([^)\s]+)(?:\s+"[^"]*")?\)/g)].map((t) => t[1])
  for (const link of links) {
    if (/^(https?:|mailto:|#)/.test(link)) continue
    const Ziel = decodeURIComponent(link.split('#')[0].split('?')[0])
    if (!Ziel) continue
    const voll = path.resolve(path.dirname(datei), Ziel)
    if (!existsSync(voll)) befunde.push(`${relativ}: toter Link -> ${link}`)
  }
  const zeilen = text.split(/\r?\n/)
  for (const zeile of zeilen) {
    if (/historisch|geplant|entfernt|geloescht/i.test(zeile)) continue
    for (const treffer of zeile.matchAll(/`((?:docs|scripts|config|content|src|host|tests|\.agents_factory)\/[A-Za-z0-9_./-]+)`/g)) {
      const p = treffer[1]
      if (p.includes('*') || p.includes('<')) continue
      if (!existsSync(path.join(ROOT, p)) && !existsSync(path.join(ROOT, p.replace(/\/$/, '')))) {
        befunde.push(`${relativ}: Pfad fehlt -> ${p}`)
      }
    }
  }
}

const docs = path.join(ROOT, 'docs')
if (!existsSync(docs)) befunde.push('fehlt: docs')
const quellen = [path.join(ROOT, 'README.md'), path.join(ROOT, 'AGENTS.md'), path.join(ROOT, 'CLAUDE.md'), ...dateien(docs)]
for (const datei of quellen) {
  if (!existsSync(datei)) {
    befunde.push(`fehlt: ${path.relative(ROOT, datei)}`)
    continue
  }
  pruefeDatei(datei)
}

if (modus === 'fallback') {
  const version = existsSync(path.join(ROOT, 'VERSION')) ? readFileSync(path.join(ROOT, 'VERSION'), 'utf8').trim() : ''
  const readme = existsSync(path.join(ROOT, 'README.md')) ? readFileSync(path.join(ROOT, 'README.md'), 'utf8') : ''
  const genannt = readme.match(/Arbeitsversion\s+([0-9]+(?:\.[0-9]+)*)/i)?.[1] ?? ''
  if (version && genannt && version !== genannt) befunde.push(`README nennt Arbeitsversion ${genannt}, VERSION sagt ${version}`)
  if (!version) befunde.push('VERSION fehlt oder ist leer')
  for (const treffer of readme.matchAll(/!\[[^\]]*\]\(([^)\s]+)\)/g)) {
    if (/^(https?:)/.test(treffer[1])) continue
    if (!existsSync(path.join(ROOT, decodeURIComponent(treffer[1])))) befunde.push(`README-Bild fehlt: ${treffer[1]}`)
  }
}

mkdirSync(path.dirname(berichtDatei), { recursive: true })
const kopf = [
  `# Nebenarbeit: ${modus === 'fallback' ? 'Fallback' : 'Hygiene'}`,
  '',
  `Geprueft: ${quellen.length} Dateien (README, AGENTS, CLAUDE, docs/**).`,
  `Befunde: ${befunde.length}`,
  '',
]
writeFileSync(berichtDatei, [...kopf, ...(befunde.length ? befunde : ['Keine Befunde.']), ''].join('\n'), 'utf8')
console.log(`${modus.toUpperCase()} dateien=${quellen.length} befunde=${befunde.length}`)
process.exit(0)
