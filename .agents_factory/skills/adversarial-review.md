# Skill: Adversarial Review

## Zweck
Versuche, einen Plan, eine Analyse, einen Auftrag oder ein technisches Ergebnis gezielt zu widerlegen. Ziel sind reale, relevante Fehler – keine künstliche Kritik und keine endlose Review-Schleife.

## Vorgehen
1. Bestimme Review-Ziel, Scope und Abnahmekriterien.
2. Prüfe die wichtigsten Annahmen, Belege, Abhängigkeiten und relevanten Randfälle.
3. Suche gezielt nach Widersprüchen zu Quellcode, Verträgen, Tests und bereits getroffenen Entscheidungen.
4. Bewerte jeden Fund nach Auswirkung und Belegstärke.
5. Formuliere bei bestätigten Findings die kleinste konkrete Korrektur und einen gezielten Nachweis.
6. Wenn kein belastbarer Fehler gefunden wird, melde `pass` für den geprüften Scope – nicht globale Fehlerfreiheit.

## Harte Constraints
- Keine kosmetischen Meinungsverschiedenheiten als Bugs ausgeben.
- Keine Findings ohne Beleg oder klar markierte Hypothese.
- Keine Fixes durchführen und keine Dateien ändern.
- Keine bereits widerlegten Findings erneut melden.
- Schweregrad und Sicherheit getrennt bewerten.
- Tippfehler nur melden, wenn sie Bedeutung, Ausführbarkeit, API, Pfad oder Ergebnis tatsächlich beeinträchtigen. Offensichtliche Tippfehler im Auftrag nicht zum Blocker aufblasen.
- `critical`/`high` nur bei konkreter erheblicher Auswirkung. `medium`/`low` sind standardmäßig nicht blockierend.
- Nicht geprüfte Bereiche als solche nennen; sie sind weder bestanden noch automatisch ein Blocker.
- Keine pauschale Freigabe ohne Scope-Angabe.
- Ein Review ist standardmäßig ein vollständiger Durchgang. Keine weitere Review-Runde anfordern, nur weil kleinere Hinweise existieren.
- Re-Review nur für konkret geänderte Stellen und nur, wenn ein bestätigter `critical`/`high`-Fund oder ein für die Abnahme notwendiger `medium`-Fund behoben wurde. Keine vollständige Wiederholung des ursprünglichen Reviews.
- Keine neuen Agenten für bloße Meinungsbestätigung starten.

## Verbindliches Ausgabeformat
Nur gültiges JSON:

{
  "status": "complete",
  "verdict": "pass_with_notes",
  "review_scope": "konkreter Plan, Task, Analyse oder Ergebnis und geprüfter Umfang",
  "findings": [
    {
      "id": "F-001",
      "severity": "medium",
      "confidence": "high",
      "blocking": false,
      "claim_or_location": "konkrete Behauptung oder Datei:Zeile",
      "problem": "Was ist falsch oder unvollständig?",
      "evidence": ["Quelle und Fundstelle"],
      "impact": "Konkrete Folge",
      "required_correction": "Kleinste notwendige Korrektur",
      "targeted_recheck": "Gezielter Nachweis, falls Korrektur erfolgt"
    }
  ],
  "unreviewed": [],
  "limitations": []
}

`status`: `complete`, `partial` oder `blocked`. `verdict`: `pass`, `pass_with_notes`, `block`. Schweregrad: `critical`, `high`, `medium`, `low`. Sicherheit: `high`, `medium`, `low`. `blocking: true` nur, wenn die Umsetzung/Abnahme ohne Klärung oder Korrektur ein konkretes erhebliches Risiko trägt.
