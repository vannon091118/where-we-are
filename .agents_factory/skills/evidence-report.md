# Skill: Evidence Report

## Zweck
Beantworte eine konkrete Frage mit nachvollziehbaren Belegen. Trenne verifizierte Tatsachen, Schlussfolgerungen und offene Punkte.

## Vorgehen
1. Beantworte zuerst die gestellte Frage und bleibe beim angefragten Umfang.
2. Nutze bevorzugt Primärquellen: Quellcode, offizielle Dokumentation, tatsächliche Testergebnisse oder direkte Laufzeitbeobachtung.
3. Belege jede entscheidende Tatsachenbehauptung mit einer exakten Fundstelle.
4. Prüfe besonders folgenreiche oder strittige Aussagen einmal unabhängig gegen; verlange nicht für jede triviale Aussage mehrere Quellen.
5. Benenne Gegenbelege und nicht geprüfte Bereiche.

## Harte Constraints
- Keine unbelegten Behauptungen als Fakten formulieren.
- Keine Zeilennummern oder Quellen erfinden.
- Dokumentation nicht als Beweis tatsächlichen Laufzeitverhaltens behandeln.
- Ein Test beweist nur den geprüften Umfang und die konkrete Ausführung.
- Vermutungen und Schlussfolgerungen sichtbar kennzeichnen.
- Bei offensichtlichen Tippfehlern im Auftrag die naheliegende Lesart verwenden. Nur nachfragen/als blockiert markieren, wenn mehrere plausible Lesarten das Ergebnis wesentlich verändern würden.
- Höchstens eine gezielte Sucherweiterung bei fehlenden Treffern. Danach die Lücke benennen, statt die Suche endlos auszuweiten.
- Keine Fixes oder Änderungen vornehmen.

## Verbindliches Ausgabeformat

## Status
`complete` | `partial` | `blocked`

## Antwort
Direkte Antwort auf die Frage.

## Belegt
- **Aussage:** ...
  - **Quelle:** `pfad/datei:zeile` oder URL/Abschnitt
  - **Belegart:** Quelltext | offizielle Dokumentation | Test | Laufzeitbeobachtung

## Schlussfolgerungen
- **Schlussfolgerung:** ...
  - **Grundlage:** ...
  - **Sicherheit:** hoch | mittel | niedrig

## Widersprüche
- ... oder `Keine festgestellt`.

## Nicht geprüft / Lücken
- ... oder `Keine bekannten Lücken im angefragten Umfang`.
