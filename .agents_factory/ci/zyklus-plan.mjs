// Standardzyklus: Vorpruefung, Plan, Umsetzungsvorschlag, zwei parallele
// Pruefungen. Die Runtime haengt den Distill selbst an; der Plan nennt ihn nicht.
export function zyklusPlan(aufgabe, klein = false, suffix = Math.random().toString(36).slice(2, 8)) {
  const text = String(aufgabe).trim()
  const vorpruefung = { rolle: 'harvest', felder: { auftrag: `Vorpruefung: ${text}. Sammle Regeln, Vertraege, Pflichtdoku und betroffene Dateien mit Pfad:Zeile.` } }
  const arbeitspaket = { rolle: 'reason', dependsOn: ['001'], felder: { frage: `Arbeitspaket fuer: ${text}. Owner, Dateien, Aenderung, Abnahmekriterium, Risiko.` } }
  return {
    name: `zyklus-${suffix}`,
    jobs: klein
      ? [vorpruefung, arbeitspaket]
      : [
          vorpruefung,
          arbeitspaket,
          { rolle: 'editor', dependsOn: ['002'], felder: { auftrag: `Unified Diff fuer: ${text}. Nur Dateien aus Job 002, Begruendung je Hunk.` } },
          { rolle: 'static-analyst', felder: { auftrag: `Pruefe die Umsetzung von: ${text} adversarial am Baum. Pfad:Zeile, Schwere, Korrektur.` } },
          { rolle: 'crosscheck', felder: { auftrag: `Pruefe, ob Doku und Aussagen zu "${text}" gegen den Baum wahr sind. Pfad:Zeile.` } },
        ],
  }
}
