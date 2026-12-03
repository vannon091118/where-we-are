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

## Diagnose

`make patch-doctor` zeigt Werkzeuge, Basisrevision, Impact-Konfiguration und
Referenzstatus. Typische Befunde: `base_mismatch` (Arbeitsbaum weiter als der
Patch), `file_exists` (CREATE auf vorhandenes Ziel), `diff_mismatch` (Diff passt
nicht zum Ausgangsinhalt), `base_revision_mismatch` (falsche Basis),
`toolchain` (fehlendes Werkzeug), `source_drift` (Referenz veraltet).
