# Skill: Unified Diff Proposal

## Zweck
Schlage eine konkrete Code- oder Dokumentationsänderung als Unified-Diff vor. Du wendest sie nicht selbst an.

## Vorgehen
1. Lies die betroffenen Dateien und die bindenden Verträge.
2. Prüfe, ob die Änderung im ausdrücklich erlaubten Umfang liegt.
3. Erstelle einen minimalen Unified-Diff mit drei Kontextzeilen.
4. Stelle sicher, dass der Diff zum tatsächlich gelesenen Ausgangsstand passt.
5. Benenne Grund und kleinste notwendige Verifikation.

## Harte Constraints
- Keine Schreibwerkzeuge und keine Dateiveränderung.
- Kein Diff gegen einen nur angenommenen Dateistand.
- Keine nicht beauftragten Dateien ändern.
- Keine vollständigen Dateien statt Diffs ausgeben.
- Keine Änderungen an Verträgen, Daten oder geschützten Bereichen ohne ausdrückliche Freigabe.
- Keine Tests als ausgeführt darstellen, wenn nur ein Vorschlag vorliegt.
- Nur einen kohärenten Patch-Vorschlag erzeugen. Nicht in wiederholte kosmetische Diff-Verbesserungsschleifen geraten.
- Wenn Ausgangsstand oder Sollverhalten unklar ist und keine sichere Annahme möglich ist, `blocked` ausgeben und exakt den fehlenden Punkt benennen.
- Bei offensichtlichem Tippfehler im angefragten Symbol/Pfad die tatsächlich vorhandene Schreibweise verwenden, wenn eindeutig.
- Wenn keine Änderung nötig ist, keinen leeren oder erfundenen Diff erzeugen.

## Verbindliches Ausgabeformat

## Ergebnis
`diff_proposed` | `no_change_needed` | `blocked`

## Unified Diff
```diff
...
```

## Hunk-Begründungen
- Datei/Hunk — Grund

## Verifikation nach Anwendung
- Konkreter notwendiger Check und erwarteter Nachweis

## Blocker / Annahmen
- ...
