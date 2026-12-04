# Doc-IDs und Kommentar-Syntax

## Zweck

Ein Code-Kommentar erklärt nicht mehr die ganze Regel. Er nennt eine stabile
Doc-ID und einen Kurzsatz; die Langfassung steht am Ziel. `DOC-…` ist eine
Erklärung, `INV-…` ist eine lokale Invariante.

## Syntax

Eine Referenz ist **genau eine Zeile**. Erlaubt sind Zeilenkommentare mit `//`,
`#` oder `--`, je nach Sprache:

```c
// DOC-001: LOC-Baseline und die harte 500er-Grenze.
// INV-001: Kein Gleitkomma im kanonischen Zustand.
```

```python
# DOC-002: Feste Phasenreihenfolge eines Ticks.
```

```lua
-- INV-002: Kein Schreiben in fremden Zustand.
```

Regeln:

- Eine ID je Zeile, danach ein Doppelpunkt und ein Kurzsatz.
- Höchstens 120 Zeichen für den Kurzsatz.
- Keine mehrzeiligen Erklärblöcke für Doc-IDs.
- Die ID muss in der Registry stehen; der Kurzsatz wiederholt nur den Zweck.
- Die Langfassung steht unter dem Pfad und Anker der Registry. Fehlt eine
  passende ID, wird sie zuerst dort angelegt; der Kurzsatz bleibt beim Ziel.
- Bestehende Kommentare bleiben unangetastet. Für neue oder geänderte
  Kommentarzeilen gilt: zitiert die Zeile eine Regel (`Regel`, `Vertrag`,
  `Invariante`, `Kanon`), nennt sie genau eine registrierte ID. Reine
  Implementierungskommentare ohne Regelzitat bleiben frei.
- Die Prüfung ist ein Diff gegen `HEAD`: nur hinzugefügte Kommentarzeilen
  werden bewertet, damit bestehende Kommentare nicht nachträglich umgeschrieben
  werden müssen.
- Ausgenommen sind Lizenzköpfe, generierte Dateien, Shebang-/Encoding-Zeilen
  und Werkzeugdirektiven.

## Registry

| ID | Pfad | Anker | Owner | Kurzsatz |
|---|---|---|---|---|
| DOC-001 | docs/00-governance/preflight-contract.md | baseline | Kernel | LOC-Baseline und die harte 500er-Grenze. |
| DOC-002 | docs/04-architecture/simulation-kernel.md | phasen | Kernel | Feste Phasenreihenfolge eines Ticks. |
| DOC-003 | docs/04-architecture/system-inventory.md | systeminventar | Kernel | Owner-Kanon und Schreibgrenzen. |
| DOC-004 | docs/05-simulation/state-machine-catalog.md | zustandsmaschinen | Kernel | Verbindliche Zustände und Ereignisse. |
| DOC-005 | docs/06-data/persistence-and-replay.md | schema | Persistence | Snapshot, Command-Log und Replay. |
| DOC-006 | docs/06-data/determinism.md | festkomma | Persistence | Deterministischer Hash und RNG-Regeln. |
| DOC-007 | docs/00-governance/ssot-constants.md | eine-uhr | Kernel | Eine Uhr und ein Normalizer. |
| DOC-008 | docs/04-architecture/simulation-kernel.md | tag | World | Tageswechsel bucht Ration und Ertrag einmal. |
| DOC-009 | docs/00-governance/preflight-contract.md | doc-pfade | Kernel | Genannte host/-Dateien müssen existieren. |
| DOC-010 | docs/02-gameplay/building-and-rooms.md | begehbare-innenraeume | World | Innenraum und Tür sind begehbar; occupied bleibt Bau-Sperre. |
| DOC-011 | docs/02-gameplay/building-and-rooms.md | darstellung | World | Nach dem Bau zeigt der Ausschnitt den neuen Raum; die Karte laesst sich ziehen. |
| DOC-012 | docs/02-gameplay/security-and-conflict.md | der-erste-zug-überfall-und-wache | Security | Der Zug steht in der Statusleiste, bevor er ankommt. |
| DOC-013 | docs/02-gameplay/population-and-identity.md | die-bewohner-in-der-lage | Population | Jede Person steht als eigene Zeile in der Lage. |
| DOC-014 | docs/02-gameplay/security-and-conflict.md | territoriale-ressourcen | Security | Eine eigene Region liefert täglich den Rohstoff, den die Heimat nicht selbst erzeugt. |
| DOC-015 | docs/08-validation/ci-gates.md | befund | Kernel | Kein CI im Baum; die lokale Kette und das Abnahmeskript sind das Gate. |
| DOC-016 | docs/09-planning/sprachplan.md | zielbild | Kernel | Registertrennung, Satzmuster und Sprachprofile als Vorhaben. |
| DOC-017 | docs/09-planning/audit-register.md | befunde | Kernel | Belegte Befunde und konsolidierte Arbeitsliste. |
| DOC-018 | docs/11-interfaces/sprachmuster.md | aufbau | Kernel | Config-Vertrag der Sprachmuster und Sprachprofile. |
| DOC-019 | docs/11-interfaces/js-kette.md | aufbau | Kernel | Prüfbare JS-Kette gegen den echten C-Kern samt Mock. |
| DOC-020 | docs/09-planning/ausnahmen.md | ausnahmen | Kernel | Formale Ausnahmen mit drei Gruenden, Pruefumfang, Ersatzbeleg und Widerruf. |
| INV-001 | docs/06-data/determinism.md | festkomma | Persistence | Kein Gleitkomma im kanonischen Zustand. |
| INV-002 | docs/04-architecture/system-inventory.md | systeminventar | Kernel | Kein Schreiben in fremden Zustand. |
| INV-003 | docs/00-governance/ssot-constants.md | eine-uhr | Kernel | Tick nur im Kernel erhöhen. |
| INV-004 | docs/00-governance/ssot-constants.md | ein-zustand-eine-quelle | Logistics | Eine Tagesration aus genau einem Lager. |
| INV-005 | docs/00-governance/ssot-constants.md | tot-ist-tot | Population | Ein Toter bleibt tot. |

Die Tabelle ist die Registry. Der Anker ist der Markdown-Slug der Zielüberschrift.

## Prüfung

`scripts/preflight_docids.py` prüft bei jedem Preflight:

- die Registry steht in dieser Datei und hat die fünf Spalten; `docs/INDEX.md`
  verlinkt sie nur,
- jede ID hat das Format `DOC-000` oder `INV-000` und ist eindeutig,
- Pfad, Anker und Owner existieren; der Owner stammt aus dem Systeminventar,
- jede Code-Referenz nennt genau eine registrierte ID in einer gültigen Zeile,
- jede neue Kommentarzeile im Diff, die eine Regel zitiert, nennt genau eine
  registrierte ID.

Ein unbekannter Anker, ein unbekannter Owner, eine unbekannte ID oder eine
mehrzeilige bzw. unvollständige Referenz ist BLOCK. Kommentare ohne Doc-ID
bleiben unverändert gültig.
