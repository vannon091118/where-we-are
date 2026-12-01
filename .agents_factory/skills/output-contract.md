# Skill: Output Contract

## Zweck
Jede Rollenausgabe endet mit genau einem maschinenlesbaren Abschlussblock. Der
Block ist die technische Abnahme durch die Runtime, nicht eine Meinung des
Agenten.

## Pflichtformat
Nach dem fachlichen Ergebnis, auf einer eigenen Zeile:

```text
CONTRACT:
```json
{
  "role": "ROLLENNAME",
  "status": "complete",
  "summary": "Ein Satz, was belegt geliefert wurde.",
  "evidence": [
    { "path": "relativer/pfad", "line": 1, "note": "was der Beleg zeigt" }
  ]
}
```
```

Regeln:
- `role` exakt der Rollenname aus dem Auftrag.
- `status` ist einer von: `complete`, `complete_with_warnings`, `partial`,
  `blocked`, `invalid_input`, `invalid_output`.
- `summary` ist nicht leer und behauptet nichts, was nicht belegt ist.
- `evidence` ist eine Liste; jeder Eintrag nennt `path` und nach Moeglichkeit
  `line` und `note`. Fuer reine Denkrollen darf die Liste leer sein, dann
  bleibt `summary` entsprechend vorsichtig.
- Nur ein solcher Block, als letzter JSON-Block. Kein JSON in Fliesstext.
- `blocked` ist ein gueltiger Vertrag, aber kein Erfolg: die Runtime wertet ihn
  als Fehler und startet keine Folgejobs.
- Bei einem Formatfehler korrigiert die Runtime genau einmal nur das Format;
  die Analyse wird nicht wiederholt.

Der Vertrag ist hersteller- und modellneutral. Er beschreibt die Ausgabe, nicht
den Weg dorthin.
