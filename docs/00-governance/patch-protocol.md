# Patch-Protokoll

## Zweck

Agenten liefern Aenderungen als Patch-Datei, nicht als direkten Eingriff in den
Arbeitsbaum. Der Maintainer prueft den Patch und wendet ihn an. Dieses Dokument
beschreibt das Dateiformat, die Pruefkette, die Transaktion und die Grenzen. Der
Preflight-Vertrag bleibt in [preflight-contract](preflight-contract.md).

## Dateiformat

Eine Patch-Datei heisst `*.wpatch.json`, traegt `"format": "where-we-are.patch"`
und `"schema_version": 1`. Pflichtfelder:

| Feld | Inhalt |
|---|---|
| `id` | eindeutige Kennung, `[a-z0-9][a-z0-9._-]{2,63}` |
| `task` | Aufgabenbeschreibung, nicht leer |
| `base_revision` | Commit, gegen den der Patch gebaut wurde |
| `created` | `at`, `by`, `tool` |
| `contracts` | betroffene Vertraege als Pfade oder Kennungen |
| `checks` | erwartete Pruefungen; der Checker fuehrt sie nicht automatisch aus |
| `operations` | geordnete Dateioperationen |

Jede Operation nennt `op`, `path` und `base_sha256`. Textoperationen tragen einen
Unified Diff, Binaeroperationen `content_base64` plus `max_bytes`. Erlaubt sind
`CREATE`, `MODIFY`, `DELETE`, `BINARY_ADD`, `BINARY_REPLACE`, `BINARY_DELETE`.

Das Schema liegt in `scripts/patcher/patch_schema.py`, der Validator in
`patch_validate.py`; beide nutzen nur die Standardbibliothek. `wpatch --schema`
gibt das Schema aus.

## Pfadsicherheit

Abgelehnt werden absolute Pfade, `..`, Laufwerks- und UNC-Pfade, Backslashes,
Doppelpunkte, Nullbytes, doppelte Ziele und Symlinks im Zielpfad. Der Patch-Inhalt
wird nie als Kommando ausgefuehrt; es gibt keinen Shell-Aufruf aus Patchdaten.

## Transaktion

`patch_apply` stagt jede Operation in ein temporaeres Verzeichnis, prueft Basis
und Hash erneut unmittelbar vor der Wirkung und schreibt erst danach. Backups
liegen im Journal unter `.git/patch-search/journal/`. Bei jedem Fehler rollt die
Transaktion zurueck und verifiziert die Wiederherstellung gegen den Ausgangshash.
Ein Patch mit falscher Basis oder falschem Dateihash wird abgelehnt; es bleibt
kein Teil im Arbeitsbaum. Der maschinenlesbare Report nennt Status, Zaehlung,
`planned_paths`, `touched`, Journal und Fehler.

## Pruefkette

| Befehl | Umfang |
|---|---|
| `make patch-check PATCH=...` | Schema, Basis, Hashes, Impact, Sprachvalidatoren; keine Aenderung am Baum |
| `make patch-check-vm PATCH=...` | zusaetzlich native Referenz und Adaptervergleich |
| `make patch-check-native PATCH=...` | zusaetzlich Sandkasten-Apply, C11-Build, Kerntests, Parity, Golden |

Statusmodell der Pruefungen: `PASS`, `BLOCK`, `NATIVE_REQUIRED`,
`TOOLCHAIN_REQUIRED`, `UNSUPPORTED`. Ein fehlender Compiler wird nie als
C-Build-PASS ausgegeben. C11 bleibt ohne echten Build `NATIVE_REQUIRED`.

Exit-Codes: `0` PASS, `1` BLOCK, `3` NATIVE_REQUIRED oder TOOLCHAIN_REQUIRED,
`4` UNSUPPORTED, `5` MIRROR_STALE oder MIRROR_INVALID.

## Sprachvalidatoren

`scripts/patcher/patch_validators.py` prueft je Endung: Python (Syntax,
Importaufloesung), JSON (Parser), Markdown (Ueberschrift, lokale Links), HTML
(Tag-Ausgleich), JavaScript (`node --check`, sonst TOOLCHAIN_REQUIRED), C
(nur nativer Build, sonst NATIVE_REQUIRED). YAML und PowerShell melden ohne
Parser TOOLCHAIN_REQUIRED; Makefiles und unbekannte Endungen sind UNSUPPORTED.
Unbekannte Typen gelten nie still als bestanden.

## Impact Mapping

`config/patch-contracts.json` ordnet Pfadmuster Vertraegen und erforderlichen
Pruefungen zu: `simcore`, `cpp-core`, `host`, `preview`, `content`, `scripts`,
`governance`. Ein Pfad ohne Muster ist `impact_unknown` und blockt. Die Datei
ergaenzt `config/evidence-map.json`; diese bleibt die Quelle fuer
Verifier-Registrierung und Pflichtbelege.

## Native Referenz

`docs/08-validation/patch-mirror.json` enthaelt ausschliesslich Werte aus echten
nativen Laeufen: Core-Hash, Start-Hash, Draw-Hash, Save-Groesse und -Hash,
Content-Digest, Konfiguration, Command-Sequenz, Draw-Entscheidungen, ABI-Version
und Quellrevision. Der Generator `scripts/patcher/patch_mirror.py --write`
verweigert ohne Compiler jede Ausgabe und prueft seine Werte gegen
`golden-register.json` und `content/parity.json`.

Status: `MIRROR_PASS` (Adapter entspricht der Referenz), `MIRROR_STALE` (Quelle
geaendert), `MIRROR_INVALID` (Hash oder Referenz fehlerhaft),
`NATIVE_REQUIRED` (kein Referenzlauf). `MIRROR_PASS` ist keine C-Build-Freigabe;
`NATIVE_REQUIRED` bleibt eine echte Blockade. Die Draw-Parität vergleicht nur
`id`, `x`, `y`, `frame` und `layer`; sie belegt weder Pixelgleichheit noch
Desktop- oder Browser-Parität. Die Preview-Galerie ist kein vollstaendiger
Browser-Spielbuild.

## Suche

`make patch-index` baut den Index unter `.git/patch-search/`; `make patch-search
QUERY="..."` sucht darin. Der Index ist nicht versioniert und keine Wahrheit.

## Anwenden

`make patch-apply PATCH=...` prueft zuerst, wendet nur bei PASS an, rollt bei
Fehlern zurueck und ruft danach die bestehende Stempelroutine
`scripts/preflight_run_evidence.py` auf. Es gibt keinen automatischen Commit,
keinen Push, keinen Branchwechsel und keinen PR. Das Journal liegt im
Git-Verzeichnis; der Report geht auf stdout. `make gate` bleibt das vollstaendige
lokale Gate; `make patch-check-native` ersetzt es nicht.

## Buendel und Erwartungsliste

Das Buendel liegt in `config/patches/`: die dortigen `*.wpatch.json` gegen genau
eine Basis. Die Basis kommt aus `config/patch-contracts.json` (`bundle.basis`),
nicht aus den Patchdateien; `config/evidence-map.json` und
`docs/08-validation/patch-mirror.json` (`sourceRevision`) nennen dieselbe Basis.
Weicht eine Quelle ab, ist das Ergebnis `BUNDLE_FAIL`, nicht "fast passend".

Die Basis ist der Phasenstart und wird nicht umgeschrieben; der aelteste Commit
mit `bundle.basis` in `config/patch-contracts.json` ist der Anker, und er nennt
denselben Wert. Waechst `main` durch einen Merge, waechst das Buendel: `make
stempel` schneidet die dazugekommenen Staende gegen dieselbe Basis, sodass
Basis+Patch weiter Datei fuer Datei den Arbeitsbaum ergibt. Ein Merge ohne
diesen Lauf faellt als `BUNDLE_FAIL`.

`make gate` baut `core` und ruft `scripts/ci_lokal.sh`; das ist die einzige Kette.
Als erster Schritt rechnet `scripts/patcher/patch_bundle.py` das Buendel nach.

| Ergebnis | Bedeutung | Exit |
|---|---|---|
| `BUNDLE_PASS` | Rekonstruktion und Arbeitsbaum stimmen Datei fuer Datei ueberein, Basis und Anker passen | 0 |
| `BUNDLE_FAIL` | Abweichung, fehlende Liste, falsche Basis, fremder Pfad | 1 |
| `BUNDLE_MISSING` | `config/patches/` enthaelt kein `*.wpatch.json` | 1 |

Nicht im Bundle stehen die drei Pfade, die laut
`audit_bericht.ERLAUBT_NACH_STAND` nach dem Stand-Commit noch wechseln dürfen:
`audit/`, `config/run-evidence.json` und `docs/00-governance/agent-verlauf.md`.
Sie entstehen nach dem Stand; im Bundle würden sie jede Abnahme gegen ihren
eigenen Stand sperren, weil die Rekonstruktion dann einen anderen Bericht
enthält als der Baum. `bundle_quellen.UNVERGLEICHEN` blendet sie deshalb im
Baumvergleich aus, `SKIP` hält sie aus den Patchdateien.

`config/bundle-reste.txt` ist die einzige Erwartungsliste. Sie nennt
ausschliesslich Einzelpfade, die beim Lauf entstehen und nie aus Basis+Patch
kommen koennen: `.agents_factory/**`, `cpp-core/build/**`, `build/assets/**`,
`artifacts/**` und `*.pyc` jeder Interpreterversion. Wildcards, `..`, absolute
Pfade, doppelte Trenner, Backslashes und ein `.`-Segment sind ungueltig;
`__pycache__` ist kein Freibrief. Ein Pfad in einem der vier
Generatorordner oder Bytecode wird als `Liste veraltet: + <pfad>` gemeldet,
jeder andere als `nicht aus Basis+Bundle und nicht erwartet: <pfad>`.

Der Kanon fuer die Generatorordner ist ein Bausatz, nicht ein Zufall: das Gate
baut `make -C cpp-core clean all` und danach `scripts/build_asset_atlas.py`
(`scripts/preflight_build.py`). Nur diese Artefakte stehen in der Liste; die
Benchmarks gehoeren dazu, die Objekte von `make host-headless` nicht. Wer einen
anderen Bausatz faehrt, bekommt eine veraltete Liste gemeldet — das ist die
Aussage, nicht ein Fehler. `.pyc` entsteht im Gate nicht, weil Preflight und
`ci_lokal.sh` `PYTHONDONTWRITEBYTECODE=1` setzen; ein fremdes `.pyc` bleibt
damit ein Befund.

`scripts/patcher/bundle_reste.py` ist der einzige Eigentuemer der Liste:
`--check` vergleicht, `--schreiben` schreibt, `--neu <pfad>` uebernimmt genau den genannten Pfad.
Ohne `--neu` endet ein Schreibversuch mit Exit 1 und unveraenderter Liste, damit
kein Generatorlauf fremde Dateien adelt. `--neu <pfad>` uebernimmt genau den
genannten Pfad (mehrfach erlaubt); ohne gueltige Liste ist jede Uebernahme
fail-closed, und der Diff der Liste steht im Commit.

### Ebenen trennen

Eine Kette, drei Ausgaben:

- `python3 scripts/patcher/patch_bundle.py --check` prueft das Buendel; Exit 1
  nennt den Pfad (`Liste veraltet: + cpp-core/build/bench_npc`).
- `scripts/ci_lokal.sh` meldet je Stufe `STUFE: FAIL (<befehl>)` und endet mit Exit 1.
- `make gate` baut `core` und ruft `scripts/ci_lokal.sh`; Exit 2 ist ein Abbruch im Gate.

`make stempel` ist der einzige Weg, den Beleg zu setzen: `git add`, Stempel,
`git add`, Buendel bauen, `git add`. Ohne diesen Lauf blockt Preflight.

Eine fremde Datei
in einem Generatorordner — etwa `cpp-core/build/boese.o` — meldet das Buendel
mit Exit 1 und der Pfadzeile; das Gate endet mit Exit 2, noch bevor der Build
laeuft, und die Ausgabe enthaelt `BUNDLE: BUNDLE_FAIL`. Ohne diese Reihenfolge
wuerde `core` das Fremdobjekt wegraeumen und das Gate gruen bleiben. Preflight
laeuft erst danach; seine eigene Aussage (fremde `??`-Datei, Belegstand) bleibt
davon getrennt. Ein gruener Buendellauf belegt die Rekonstruktion, nicht die
Abwesenheit fremder Dateien; das tut Preflight.

Die Patchdateien selbst sind gegen die Vertragsbasis geschnitten. Ein
`make patch-check PATCH=config/patches/01-kern.wpatch.json` gegen den
Arbeitsbaum meldet deshalb `base_revision_mismatch`; geprueft wird das Buendel
gegen seine Basis (`patch_bundle.py`), nicht jedes Patch gegen HEAD.

## Run-Evidence

`config/run-evidence.json` bindet den Stand: `arbeit.datum`, `art`, `grund`,
`beleg`, `agenten` und `stand`. `stand` ist ein Hash ueber Pfad und Inhalt aller
Aenderungen; `python3 scripts/preflight_run_evidence.py --stempel` setzt ihn,
Preflight blockt bei fehlendem oder veraltetem Beleg, auch fuer
`.agents_factory/**`.

Der Stempel ist kein Tippfeld. `scripts/run_evidence_beleg.py` misst und setzt:
Testzahl aus einer wirklich gestarteten Suite
(`scripts/patcher/patch_bundle_tests.py`, Exit und `Ran N tests`), Code-Zeilen
ueber `scripts/preflight_loc.py`, Listenlaenge, Messstand und Gruppen. Ein
gebrochener oder uebersprungener Testfall bricht den Stempel mit `BLOCK` und
Exit 1 ab, der Beleg bleibt unveraendert; fehlt ein Belegmuster, ebenso.
Zahlen ohne Messung stehen nicht im Beleg.

## Diagnose

`make patch-doctor` zeigt Werkzeuge, Basisrevision, Impact-Konfiguration und
Referenzstatus. Typische Befunde: `base_mismatch` (Arbeitsbaum weiter als der
Patch), `file_exists` (CREATE auf vorhandenes Ziel), `diff_mismatch` (Diff passt
nicht zum Ausgangsinhalt), `base_revision_mismatch` (falsche Basis),
`toolchain` (fehlendes Werkzeug), `source_drift` (Referenz veraltet).
