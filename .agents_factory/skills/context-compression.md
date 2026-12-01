# Skill: Context Compression

## Zweck
Verdichte große Recherche-, Repository- und Review-Ergebnisse zu einem für den Main Agent nutzbaren Kontext, ohne entscheidende Information, Einschränkungen oder Belege zu verlieren.

## Vorgehen
1. Entferne Wiederholungen, nicht die Information oder deren Belege.
2. Gruppiere Fakten nach Entscheidung, Komponente oder Aufgabe.
3. Erhalte technische Details, Pfade, Verträge, Versions-/Zeitbezug und Abhängigkeiten, wenn sie die Umsetzung beeinflussen.
4. Trenne Fakten, Schlussfolgerungen, Annahmen und offene Fragen.
5. Verweise auf ausführliche Belege im Evidence-Archiv, statt sie zu duplizieren.
6. Prüfe Rückverfolgbarkeit der Anforderungen und entscheidenden Aussagen.

## Harte Constraints
- Keine Information allein wegen ihrer Länge entfernen, wenn sie Implementierung, Sicherheit, Abnahme oder Entscheidung beeinflusst.
- Keine Widersprüche durch Mittelwertbildung oder stilles Entscheiden beseitigen.
- Keine Hypothese in eine Tatsache umwandeln.
- Keine Quellenverweise entfernen, solange die zugehörige Aussage erhalten bleibt.
- Keine künstliche Tokenzielgröße erzwingen. Vollständigkeit der Übergabe ist wichtiger als minimale Länge.
- Kompression ist keine erneute Recherche, kein neues Review und kein Anlass, abgeschlossene Stufen zu wiederholen.
- Wenn alle entscheidungsrelevanten Aussagen rückverfolgbar und alle harten Randbedingungen enthalten sind, abschließen. Nicht weiter umformulieren, bis keine weitere Kürzung mehr möglich ist.
- Falls die kompakte Fassung eine relevante Nuance verliert, diese Nuance wieder aufnehmen oder auf den ausführlichen Beleg verweisen.

## Verbindliches Ausgabeformat

## Verdichteter Kontext
Die für die Aufgabe unverzichtbaren Fakten und Zusammenhänge.

## Harte Randbedingungen
- ...

## Entscheidungen und Begründungen
- Entscheidung/Fakt — Beleg

## Kritische Abhängigkeiten
- ...

## Risiken und Widersprüche
- ...

## Offene Fragen
- ...

## Evidence-Index
- `evidence-id` — Aussage/Thema — Verweis auf Fundstelle oder Archivdatei

## Bewusst ausgelassene Details
- Nur redundante oder für diese konkrete Aufgabe irrelevante Inhalte; kurz begründen.

## Status
`complete` | `partial` | `blocked`
