// Prozessstart fuer Slot B: Programm und Argumente getrennt, keine Shell,
// vollstaendige Ausgabe. Separat testbar, ohne die Pipeline zu importieren.
import { spawn } from 'node:child_process'
import path from 'node:path'
import { fileURLToPath } from 'node:url'

export const ROOT = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '../..')
const CI = path.join(ROOT, '.agents_factory', 'ci')

export function seitenlauf(programm, argumente = [], optionen = {}) {
  const programmPfad = path.isAbsolute(programm) ? programm : path.join(CI, programm)
  const cwd = optionen.cwd ?? ROOT
  const env = optionen.env ?? process.env
  return new Promise((fertig) => {
    const kind = spawn(process.execPath, [programmPfad, ...argumente], { cwd, env, windowsHide: true })
    let stdout = ''
    let stderr = ''
    kind.stdout.on('data', (d) => (stdout += d))
    kind.stderr.on('data', (d) => (stderr += d))
    kind.on('error', (fehler) => fertig({ exit: 2, stdout, stderr: `${stderr}${fehler.message}` }))
    kind.on('close', (c) => fertig({ exit: c ?? 2, stdout, stderr }))
  })
}
