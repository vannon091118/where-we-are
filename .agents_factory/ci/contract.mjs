import { readFile } from 'node:fs/promises'
import path from 'node:path'

export async function ladeVertrag(base) {
  try {
    return JSON.parse(await readFile(path.join(base, 'contracts', 'output.json'), 'utf8'))
  } catch {
    return null
  }
}

export function pruefeAusgabe(text, rolle, vertrag) {
  if (!vertrag) return { ok: false, format: false, grund: 'Vertragsdatei fehlt' }
  const zeilen = String(text).split(/\r?\n/)
  let stelle = -1
  for (let i = 0; i < zeilen.length; i += 1) {
    if (new RegExp(`^${vertrag.marker}:\\s*$`).test(zeilen[i])) stelle = i
  }
  if (stelle < 0) return { ok: false, format: true, grund: 'CONTRACT-Block fehlt' }
  const treffer = zeilen.slice(stelle).join('\n').match(/```json\s*([\s\S]*?)```/i)
  if (!treffer) return { ok: false, format: true, grund: 'CONTRACT-JSON fehlt' }
  let daten
  try {
    daten = JSON.parse(treffer[1])
  } catch (fehler) {
    return { ok: false, format: true, grund: `CONTRACT-JSON ungueltig: ${fehler.message}` }
  }
  if (!daten || typeof daten !== 'object' || Array.isArray(daten)) {
    return { ok: false, format: true, grund: 'CONTRACT-JSON ist kein Objekt' }
  }
  for (const [feld, regel] of Object.entries(vertrag.required ?? {})) {
    if (!(feld in daten)) return { ok: false, format: true, grund: `CONTRACT-Feld fehlt: ${feld}` }
    if (regel.type === 'string' && typeof daten[feld] !== 'string') return { ok: false, format: true, grund: `CONTRACT-Feld ${feld} ist kein String` }
    if (regel.type === 'array' && !Array.isArray(daten[feld])) return { ok: false, format: true, grund: `CONTRACT-Feld ${feld} ist kein Array` }
    if (regel.minLength && String(daten[feld]).length < regel.minLength) return { ok: false, format: true, grund: `CONTRACT-Feld ${feld} ist zu kurz` }
    if (regel.minItems && Array.isArray(daten[feld]) && daten[feld].length < regel.minItems) return { ok: false, format: true, grund: `CONTRACT-Feld ${feld} hat zu wenige Eintraege` }
    if (regel.enumFrom && !(vertrag[regel.enumFrom] ?? []).includes(daten[feld])) return { ok: false, format: true, grund: `CONTRACT-Status ungueltig: ${daten[feld]}` }
  }
  if (vertrag.roleField && daten[vertrag.roleField] !== rolle) {
    return { ok: false, format: true, grund: `CONTRACT-Rolle ${daten[vertrag.roleField]} passt nicht zu ${rolle}` }
  }
  // Pruefrollen muessen ihr Urteil als Findings-Array ausdruecken. Ein leerer
  // Befund ist als `pass` mit leerem Array erlaubt, aber nicht als Schweigen.
  if ((vertrag.rolesWithFindings ?? []).includes(rolle)) {
    if (!Array.isArray(daten.findings)) {
      return { ok: false, format: true, grund: 'CONTRACT-Feld findings fehlt (Array, darf leer sein)' }
    }
    if (!(vertrag.verdicts ?? []).includes(daten.verdict)) {
      return { ok: false, format: true, grund: 'CONTRACT-Feld verdict fehlt oder ist ungueltig' }
    }
    for (const [index, fund] of daten.findings.entries()) {
      if (!fund || typeof fund !== 'object' || Array.isArray(fund)) {
        return { ok: false, format: true, grund: `CONTRACT-Finding ${index + 1} ist kein Objekt` }
      }
      for (const feld of vertrag.findingFields ?? []) {
        if (!(feld in fund)) return { ok: false, format: true, grund: `CONTRACT-Finding ${index + 1}: ${feld} fehlt` }
      }
    }
  }
  const erfolg = daten.status === 'complete' || daten.status === 'complete_with_warnings'
  return { ok: erfolg, format: false, status: daten.status, grund: erfolg ? '' : `Vertragsstatus ${daten.status}` }
}

// Rollen mit Urteil brauchen im Korrekturversuch genau dieselben Zusatzfelder.
// Ohne diesen Hinweis wiederholte der Agent den Formatfehler (Run 74, Job 004).
const ZUSATZ_FELDER = {
  crosscheck: ' Zusaetzlich Pflicht: `verdict` (pass | pass_with_notes | block) und `findings` als Array, darf leer sein, je Eintrag id, severity, problem, required_correction.',
  'red-team': ' Zusaetzlich Pflicht: `verdict` (pass | pass_with_notes | block) und `findings` als Array, darf leer sein, je Eintrag id, severity, problem, required_correction.',
}

export function korrekturHinweis(grund, rolle) {
  return `Die vorherige Ausgabe erfuellte den Output-Contract nicht (${grund}). Ergänze ausschließlich den fehlenden CONTRACT-Block mit role=${rolle}, status, summary und evidence.${ZUSATZ_FELDER[rolle] ?? ''} Wiederhole keine Analyse.`
}
