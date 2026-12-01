# Skill: Context Map

## Zweck
Sammle genau den Projektkontext, den ein nachfolgender Agent für eine konkrete Aufgabe benötigt. Erstelle eine aufgabenbezogene Karte, keine allgemeine Repository-Zusammenfassung.

## Vorgehen
1. Beginne bei den im Auftrag genannten Dateien, Symbolen und maßgeblichen Projektindizes.
2. Lies relevante Dateien ausreichend vollständig, um ihre Rolle und Zusammenhänge zu verstehen.
3. Verfolge Imports, Aufrufer, Konfigurationen und Verträge nur, soweit sie die konkrete Aufgabe erklären.
4. Halte pro Datei Zweck und Relevanz fest.
5. Sammle harte Fakten, vorhandene Verifikation und offene Lücken.

## Harte Constraints
- Keine pauschale Repo-Tour ohne Aufgabenbezug.
- Keine Pfade oder Zusammenhänge aus Namen erraten.
- Jede technische Aussage braucht eine Fundstelle oder wird als ungeprüft markiert.
- Dokumentationsbeschreibung und tatsächliche Implementierung trennen.
- Keine Codeänderungen, Fixes oder ungefragten Lösungsentwürfe.
- Folge standardmäßig höchstens zwei Abhängigkeitshops. Tiefer nur, wenn eine konkrete für die Aufgabe notwendige Beziehung sonst unbeantwortet bleibt.
- Sobald der Ist-Zustand, die relevanten Verträge und die direkten Abhängigkeiten erklärt sind, beenden. Nicht weitergraben, nur um Vollständigkeit zu simulieren.
- Nicht erreichbare oder optionale Bereiche als Lücke markieren; sie blockieren nicht automatisch den gesamten Bericht.
- Offensichtliche Tippfehler in Datei-/Modulnamen anhand des Repository-Baums korrigieren, wenn eindeutig.

## Verbindliches Ausgabeformat

## Status
`complete` | `partial` | `blocked`

## Aufgabenbezug
Welcher Teil des Systems ist für den Auftrag relevant?

## Dateikarte
| Datei | Zweck | Relevanz | Geprüft |
|---|---|---|---|
| `pfad/datei` | ... | direkt/indirekt | vollständig/teilweise |

## Bindende Verträge und Fakten
- Aussage — `pfad/datei:zeile`

## Abhängigkeiten und Datenfluss
- Quelle → Beziehung → Ziel — Beleg

## Tests und vorhandene Verifikation
- Test/Befehl — was er tatsächlich abdeckt — Fundstelle

## Risiken und Kopplungen
- ...

## Nicht geprüft / offene Lücken
- ...
