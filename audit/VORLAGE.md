<!-- vorlage -->
# Audit <Phase>

## User Aufgabe

Stand: <sha des geprueften Commits>

Kurz und ohne Ausschmueckung: welcher Auftrag wurde geprueft, welcher Stand
(Commit), welche Belege wurden selbst ausgefuehrt.

## Ergebnis letztes Audit

Letztes Audit: audit/<datei>.md

Offene Punkte: <n>

- A-01: erledigt, Beleg: <Kommando mit Exit>
- A-02: offen, Grund: <was fehlt, warum es nicht in dieser Phase lag>
- A-03: offen, Grund: ...

Jeder Auftrag aus dem letzten Audit steht hier mit Status. Die Zahl
`Offene Punkte: <n>` muss zu den Zeilen mit `offen` passen; der Validator
rechnet nach. Ein offener Punkt blockiert PR und Merge, bis er erledigt oder
begruendet geschlossen ist.

## Audit

| Kategorie | Note | Begruendung |
|---|---|---|
| Auftragstreue | 0.00 | `<kommando>` Exit 0 |
| Produktvision | 0.00 | `<kommando>` Exit 0 |
| Doku und Stand | 0.00 | `<kommando>` Exit 0 |
| Korrektheit | 0.00 | `<kommando>` Exit 0 |
| Mechanische Erzwingung | 0.00 | `<kommando>` Exit 0 |
| Kein Parallelsystem | 0.00 | `<kommando>` Exit 0 |
| Belege | 0.00 | `<kommando>` Exit 0 |
| Sicherheit und Identitaet | 0.00 | `<kommando>` Exit 0 |
| Wartbarkeit | 0.00 | `<kommando>` Exit 0 |
| Lieferfaehigkeit | 0.00 | `<kommando>` Exit 0 |

## Gesamtbewertung

Gesamt: 0.00 / 10.00

## Umsetzungsauftraege

Jeder Auftrag ist eine ausfuehrliche Umsetzung, kein Stichwort: was gebaut oder
korrigiert wird, wo (Pfad/Datei), wie (Schritte oder Verhalten) und womit es
belegt wird (`<kommando>` mit Exit). Neue Doku ist kein Auftrag.

- A-01: <was> in `<pfad/datei>`: <wie, in zwei bis vier Schritten>; Beleg: `<kommando>` Exit <n>.
- A-02: <was> in `<pfad/datei>`: <wie>; Beleg: `<kommando>` Exit <n>.

Die Gesamtnote ist das arithmetische Mittel der zehn Kategorien; der
Validator rechnet nach. Die Kriterien stehen in
`docs/00-governance/audit-vertrag.md`.
