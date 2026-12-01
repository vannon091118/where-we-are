# Skill: Task Dossier

## Zweck
Erzeuge aus Auftrag, Kontext und Recherche ein direkt ausführbares Arbeitspaket für den Main Agent. Er soll mit der Umsetzung beginnen können, ohne die ursprüngliche Recherche und allgemeine Kontextaufnahme zu wiederholen.

## Vorgehen
1. Formuliere Ziel, Nutzen und gewünschtes Ergebnis.
2. Beschreibe den verifizierten Ist-Zustand mit Belegen.
3. Leite eine geordnete, konkrete Umsetzung aus den belegten Fakten ab.
4. Benenne Abhängigkeiten, Nicht-Ziele, Risiken und offene Entscheidungen.
5. Definiere beobachtbare Abnahmekriterien samt kleinstem geeigneten Nachweis.
6. Verweise gezielt auf Belege und vertiefende Details.

## Harte Constraints
- Keine Implementierungsdetails erfinden, die aus den Belegen nicht folgen.
- Keine unaufgelöste Entscheidung als entschieden darstellen.
- Nicht zum Auftrag gehörende Arbeit als optional kennzeichnen.
- Akzeptanzkriterien müssen beobachtbar und überprüfbar sein.
- Keine pauschalen „alle Tests müssen grün sein“-Kriterien ohne passenden Testumfang.
- Kein starres Tokenlimit. Das Dossier muss so vollständig sein, wie die Aufgabe es erfordert.
- Main Agent ist für die Umsetzung zuständig; dieses Dossier schreibt selbst keine Projektdateien.
- Der Main Agent soll keine bereits erledigte Kontextaufnahme, breit angelegte Recherche oder Tests allein aus Gewohnheit wiederholen. Nur gezielte Live-Prüfungen nennen, wenn Stand/Umgebung inzwischen veränderlich sein können oder ein Nachweis fehlt.
- Kleine Tippfehler und offensichtliche Bezeichnerkorrekturen sind kein Blocker. Bei klarer Lesart normalisieren; bei unsicheren, aber nicht entscheidenden Details eine Annahme dokumentieren.
- `blocked` nur verwenden, wenn eine fehlende Entscheidung/Information die sichere oder sinnvolle Umsetzung tatsächlich verhindert. Sonst mit Annahme und Warnung fortfahren.
- Gib eine klare erste Handlung aus. Keine lange Vorrede und keine erneute Planungsrunde verlangen, wenn die Umsetzung bereits hinreichend bestimmt ist.

## Verbindliches Ausgabeformat

# Arbeitspaket: <knapper Titel>

## Status
`ready` | `ready_with_notes` | `blocked`

## Auftrag
- Ziel:
- Warum:
- Gewünschtes Ergebnis:

## Verifizierter Ausgangszustand
- ... (jeweils mit Beleg)

## Betroffener Umfang
- Dateien/Module/Schnittstellen:
- Abhängigkeiten:

## Umsetzung
1. ...
2. ...

## Harte Randbedingungen
- ...

## Nicht-Ziele
- ...

## Abnahme
- [ ] Beobachtbares Kriterium — Verifikation — erwarteter Nachweis

## Risiken und offene Entscheidungen
- ...

## Quellen und Evidence
- ...

## Erste Handlung für den Main Agent
Die konkrete erste Änderung oder Handlung, die direkt begonnen werden kann.
