# Beleg: Defold-Archiv

Stand 30.11.2026. Dieser Beleg hält den physischen Archivschritt aus D-79 fest:
Sieben Defold-Dateien sind aus dem versionierten Baum nach `legacy/defold/`
verschoben. Es wurde kein Quellcode geändert und kein Build umgestellt.

## Ausgangslage

D-79 erklärte Defold, Lua und die C++-Extension zum Archiv. Bis zu diesem Schritt
lagen die Dateien noch im Baum. Ein Defold-Build war nie Teil des Host-Builds;
`host/Makefile`, `cpp-core/Makefile`, `scripts/` und die CI-Dateien enthielten
keinen Verweis auf die Extension.

## Verschobene Dateien

| Alt (HEAD, im Baum gelöscht) | Neu (Archiv) | SHA-256 |
|---|---|---|
| `game.project` | `legacy/defold/game.project` | `d410a3e9df6c94dac5e354cb19f22008520dc68b402e72548f96b72873982a00` |
| `main/main.collection` | `legacy/defold/main/main.collection` | `77a45563be168cab5c0c1c07248aa32b8ca663733fecf6ee1904a21b0de63e0b` |
| `main/main.go` | `legacy/defold/main/main.go` | `053c1362f32deb62127244f89c71bf59b745d353e6b98dc8235b287366eb7467` |
| `main/main.script` | `legacy/defold/main/main.script` | `2ccc2c75d007a92e206b820c550530f55dc3906cb7215b8d35c6ab3a97c3940e` |
| `simcore/ext.manifest` | `legacy/defold/simcore/ext.manifest` | `67c37aaff30dff7aa1c2803cc2a20cb07c28a18f91966d5b3dc26fb7b8a37db5` |
| `simcore/ext.properties` | `legacy/defold/simcore/ext.properties` | `1797c81ece74ebba9ed208a3b541b6d521094c5901d2dd0d179eabe48407e374` |
| `simcore/src/simcore_extension.cpp` | `legacy/defold/simcore/src/simcore_extension.cpp` | `01b31c05fc78b86bdc0834d4de03e92ccb7ef86d86907de192284a6db553d8f0` |

Die Hashes wurden nach dem Verschieben aus den Zieldateien gelesen. Die
Verzeichnisse `main/` und `simcore/src/simcore_extension.cpp` sind damit aus dem
Baum verschwunden; `simcore/include/` und die übrigen Kernquellen bleiben
unberührt.

## Ablage

- `legacy/` steht in `.gitignore` (`/legacy/`) und ist **nicht versioniert**.
- `legacy/` ist in `config/preflight.json` unter `exclude_directories` vom Scan
  ausgeschlossen.
- Die Dateien bleiben auf diesem Rechner erhalten; andere Klone sehen sie nicht.
- `game.project` ist nicht mehr die Projektwurzel; es gibt kein Defold-Projekt
  im Baum.

## Prüfungen

1. `host/Makefile` und `cpp-core/Makefile` nennen keine Extension und bauen sie
   nicht; an beiden Dateien wurde nichts geändert.
2. `scripts/`, `.github/` und `.circleci/` enthalten keinen Verweis auf
   `simcore_extension`, `ext.manifest` oder `game.project`.
3. Die aktiven Dokumente nennen die neuen Pfade oder sprechen nur noch vom
   Archiv; die historischen Changelog-Einträge bleiben unverändert.
4. Preflight vor dem Schritt: PASS. Preflight nach dem Schritt: PASS.
5. Git sieht sieben Löschungen im versionierten Baum, keine Änderung an
   Quellcode; drei davon liegen unter `simcore/`, der Index enthält für sie nur
   Löschungen.

## Provenienz der gestagten Löschungen

Die Spalte Alt nennt HEAD-Pfade; sie existieren nur noch als Git-Objekte. Der
Index enthält für alle sieben Dateien ausschließlich Löschungen, keine
Modifikationen (`git diff --cached --name-status`). Für die drei Pfade unter
`simcore/` sind die HEAD-Blobs nach Entfernen der CRLF-Zeilenenden byte-gleich
mit den Archivdateien:

| HEAD-Objekt | SHA-256 ohne CR | Archivdatei |
|---|---|---|
| `HEAD:simcore/ext.manifest` | `80855ea0dd4c2ef3feb903d2bd4dde46f1d0900a938ac0c4d846b0e3da0f5b10` | `legacy/defold/simcore/ext.manifest` |
| `HEAD:simcore/ext.properties` | `a1a7dcdfa75b2ac3b5355bfb961a982dc806d474505488ea27132a945b744a37` | `legacy/defold/simcore/ext.properties` |
| `HEAD:simcore/src/simcore_extension.cpp` | `c6584c96248d239f35af425dfd75ad626a5e3ca32d73de9f7c81eaf1a259e344` | `legacy/defold/simcore/src/simcore_extension.cpp` |

Die rohen Hashes unterscheiden sich nur durch CRLF (`core.autocrlf=true`).
`git show HEAD:<pfad> | tr -d '\r' | sha256sum` und dieselbe Rechnung auf der
Archivdatei liefern die Werte oben. Damit sind die gestagten Löschungen die
physische Umsetzung von D-79, keine Änderung aus einem späteren Auftrag.

## Bereinigung der Verweise

- `config/loc-limits.json`: Der Baseline-Eintrag für
  `simcore/src/simcore_extension.cpp` ist entfernt. Die Prüfung bleibt PASS;
  die Datei existiert nicht mehr, der Eintrag war wirkungslos.
- `config/preflight.json` und `.gitignore`: `legacy/` ist bereits aus Scan und
  Versionierung ausgenommen; keine Änderung nötig.
- `scripts/`, `.github/`, `.circleci/`, `host/Makefile` und `cpp-core/Makefile`:
  kein Treffer auf `game.project`, `main/main.*`, `simcore/ext.*` oder
  `simcore_extension`; keine Änderung nötig.
- Die aktiven Dokumente nennen die Dateien nur noch als Archiv unter
  `legacy/defold/`.

## Wiederherstellung

Eine Reaktivierung wäre eine neue Entscheidung mit eigenem Gate. Sie erbt keinen
Desktop-Beleg. Die Dateien lassen sich aus `legacy/defold/` zurückkopieren; die
Hashes oben erlauben eine byte-genaue Prüfung. Die Kategorie-Metadaten in
`config/loc-limits.json` bleiben der Stand der letzten Kalibrierung; eine
Neuberechnung ist ein eigener Schritt und verschiebt keine Grenze.
