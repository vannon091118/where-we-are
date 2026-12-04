// Prueft die Rollen-Registry: Kopfzeilen, Ziele, jobs/*.json gegen roles/*.txt.
// Exit 1 bei jedem Fehler; keine stille Ausnahme.
// --root <repo> prueft einen anderen Baum mit derselben Ablage (.agents_factory/roles, .agents_factory/jobs).
// --self-test prueft die Pruefung ueber die CLI, nicht ueber die Innenfunktion.
import { spawnSync } from 'node:child_process'
import { mkdirSync, mkdtempSync, readdirSync, rmSync, writeFileSync } from 'node:fs'
import { tmpdir } from 'node:os'
import path from 'node:path'
import { fileURLToPath } from 'node:url'
import { ladeRollen } from './rollen.mjs'

const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
const SELBST = fileURLToPath(import.meta.url)

function pruefe(rollenVerzeichnis, jobsVerzeichnis) {
  const stand = ladeRollen(rollenVerzeichnis)
  const fehler = [...stand.fehler]
  let jobs = []
  try {
    jobs = readdirSync(jobsVerzeichnis).filter((n) => n.endsWith('.json')).sort()
  } catch (f) {
    fehler.push(`Jobvorlagen nicht lesbar (${f.message}): ${jobsVerzeichnis}`)
  }
  for (const datei of jobs) {
    if (!stand.rollen.has(datei.slice(0, -5))) fehler.push(`jobs/${datei}: keine Rollendatei`)
  }
  return { fehler, anzahl: stand.rollen.size, faehig: stand.faehig.size, jobs: jobs.length }
}

if (process.argv.includes('--self-test')) {
  const basis = mkdtempSync(path.join(tmpdir(), 'rollen-check-'))
  const fall = (name, dateien) => {
    const dir = path.join(basis, name)
    const rollen = path.join(dir, '.agents_factory', 'roles')
    mkdirSync(rollen, { recursive: true })
    mkdirSync(path.join(dir, '.agents_factory', 'jobs'), { recursive: true })
    for (const [datei, inhalt] of Object.entries(dateien)) {
      // Schluessel mit 'jobs/' landen in der Jobablage, alles andere im Rollenordner.
      writeFileSync(datei.startsWith('jobs/') ? path.join(dir, '.agents_factory', datei) : path.join(rollen, datei), inhalt)
    }
    return dir
  }
  // Der Selbsttest faehrt die CLI: ein Fehler im Argumentpfad waere sonst unsichtbar.
  const exit = (dir) => spawnSync(process.execPath, [SELBST, '--root', dir], { encoding: 'utf8' }).status
  const gut = 'SKILLS: x\n\nHANDOFF: ja\nZIEL: alle\nWERKZEUGE: read_file\n'
  const faelle = {
    gueltig: [{ 'a.txt': gut, 'b.txt': gut }, 0],
    ohneKopf: [{ 'a.txt': 'SKILLS: x\n' }, 1],
    ohneWerkzeuge: [{ 'a.txt': 'SKILLS: x\nHANDOFF: nein\n' }, 1],
    zielOhneRolle: [{ 'a.txt': 'SKILLS: x\nHANDOFF: ja\nZIEL: fehlt\nWERKZEUGE: keine\n' }, 1],
    zielBeiNein: [{ 'a.txt': 'SKILLS: x\nHANDOFF: nein\nZIEL: b\nWERKZEUGE: keine\n' }, 1],
    jobOhneRolle: [{ 'a.txt': gut, 'jobs/g.json': '{}' }, 1],
    alleGemischt: [{ 'a.txt': 'SKILLS: x\nHANDOFF: ja\nZIEL: alle, b\nWERKZEUGE: keine\n' }, 1],
    keineGemischt: [{ 'a.txt': 'SKILLS: x\nHANDOFF: nein\nWERKZEUGE: keine, read_file\n' }, 1],
    ohneSkills: [{ 'a.txt': 'HANDOFF: nein\nWERKZEUGE: keine\n' }, 1],
    kopfDoppelt: [{ 'a.txt': 'SKILLS: x\nHANDOFF: ja\nHANDOFF: nein\nZIEL: alle\nWERKZEUGE: keine\n' }, 1],
    kopfImBlock: [{ 'a.txt': 'SKILLS: x\nHANDOFF: ja\nZIEL: alle\nWERKZEUGE: read_file\n\n```\nWERKZEUGE: keine\n```\n' }, 0],
    leeresVerzeichnis: [{}, 1],
    fremdeDatei: [{ 'a.TXT': 'SKILLS: x\n' }, 1],
  }
  let rot = 0
  for (const [name, [dateien, erwartet]] of Object.entries(faelle)) {
    const ist = exit(fall(name, dateien))
    if ((ist === 0 ? 0 : 1) !== erwartet) {
      console.log(`ROLLEN: SELFTEST FAIL ${name}: erwartet ${erwartet}, Exit ${ist}`)
      rot += 1
    }
  }
  // Die aufgeloeste Zielpolitik ist selbst Pruefgegenstand: ein Ziel-only-Empfaenger
  // (publish) muss erreichbar bleiben, die eigene Rolle auch, ein reiner Absender nicht.
  const politik = fall('politik', {
    'sender.txt': 'SKILLS: x\nHANDOFF: ja\nZIEL: alle\nWERKZEUGE: keine\n',
    'empfaenger.txt': 'SKILLS: x\nHANDOFF: nein\nZIELBAR: ja\nWERKZEUGE: keine\n',
    'nurSender.txt': 'SKILLS: x\nHANDOFF: ja\nZIEL: alle\nZIELBAR: nein\nWERKZEUGE: keine\n',
  })
  if (exit(politik) !== 0) {
    console.log('ROLLEN: SELFTEST FAIL politikFixtures: Exit ungleich 0')
    rot += 1
  }
  const poli = ladeRollen(path.join(politik, '.agents_factory', 'roles'))
  const zie = poli.ziele.get('sender') ?? new Set()
  const politikFaelle = {
    empfaengerErreichbar: zie.has('empfaenger'),
    eigeneRolleErreichbar: zie.has('sender'),
    nurSenderNichtErreichbar: !zie.has('nurSender'),
  }
  // Erwartete Zielpolitik als Namen, nicht als Zahl: eine Aenderung an dieser
  // Liste ist eine Politikentscheidung und muss hier bewusst passieren.
  const ERWARTETE_ZIELE = [
    'harvest', 'reason', 'crosscheck', 'synthesize', 'harden', 'compress', 'publish',
    'thinker', 'code-searcher', 'code-researcher', 'file-picker', 'editor', 'kontext',
    'basher', 'gate', 'evil-twin', 'red-team', 'static-analyst', 'test-agent',
    'export-mapper', 'function-mapper',
  ]
  const echt = ladeRollen(path.join(ROOT, '.agents_factory', 'roles'))
  const echtZiele = echt.ziele.get('editor') ?? new Set()
  if (echt.rollen.size) {
    politikFaelle.zielzahlWieErwartet = echtZiele.size === ERWARTETE_ZIELE.length
    politikFaelle.zielnamenWieErwartet = ERWARTETE_ZIELE.every((n) => echtZiele.has(n))
    politikFaelle.postCommitNichtErreichbar = !echtZiele.has('post-commit')
    politikFaelle.distillNichtErreichbar = !echtZiele.has('distill')
  }
  for (const [name, ok] of Object.entries(politikFaelle)) {
    if (!ok) {
      console.log(`ROLLEN: SELFTEST FAIL ${name}`)
      rot += 1
    }
  }
  rmSync(basis, { recursive: true, force: true })
  const gesamt = Object.keys(faelle).length + Object.keys(politikFaelle).length + 1
  console.log(rot ? `ROLLEN: SELFTEST FAIL (${rot})` : `ROLLEN: SELFTEST PASS (${gesamt} Faelle)`)
  process.exit(rot ? 1 : 0)
}

const probe = process.argv.indexOf('--root')
// --root ohne Pfad darf nicht still den aktuellen Baum pruefen: ein Tippfehler
// ergaebe sonst ein falsches Gruen.
if (probe >= 0 && (!process.argv[probe + 1] || process.argv[probe + 1].startsWith('-'))) {
  console.log('ROLLEN: FEHLER --root braucht einen Pfad')
  process.exit(1)
}
const basis = probe >= 0 ? path.resolve(process.argv[probe + 1]) : ROOT
const { fehler, anzahl, faehig, jobs } = pruefe(
  path.join(basis, '.agents_factory', 'roles'),
  path.join(basis, '.agents_factory', 'jobs'),
)
for (const f of fehler) console.log(`ROLLEN: FEHLER ${f}`)
console.log(`ROLLEN: ${fehler.length ? `FAIL (${fehler.length})` : `PASS (${anzahl} Rollen, ${faehig} handoff-faehig, ${jobs} Jobvorlagen)`}`)
process.exit(fehler.length ? 1 : 0)
