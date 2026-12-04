# Gate: lokal, ein Befehl

Stand 04.12.2026. Autoritativ sind ausschliesslich die Pruefungen, die lokal im
selben Baum laufen. Es gibt genau eine Kette: `make gate` baut `core` und ruft
`bash scripts/ci_lokal.sh`; der `pre-commit`-Hook fuehrt Preflight zusaetzlich
bei jedem Commit aus. GitHub Actions, CircleCI, GitLab CI und vergleichbare
Server-Pipelines sind ausgeschlossen (Nutzerentscheidung, 03.12.2026). Es liegt
keine Workflow-, Pipeline- oder CI-Konfigurationsdatei im Repository;
`git ls-files` ist der Beleg dafuer, und `kein_ci()` in
`scripts/audit_bericht.py` blockt Preflight und Abnahme, sobald eine auftaucht.

## Stufen

| Stufe | Befehl | Was sie belegt |
|---|---|---|
| Buendel | `python3 scripts/patcher/patch_bundle.py --check` | Basis + Patch ergibt den Arbeitsbaum Datei fuer Datei |
| Kette | `bash scripts/ci_lokal.sh` | Preflight, Paritaetsvektor, Goldwerte, Patch-Suiten, Reste, Red-Team, `compileall`; endet mit `CI_LOKAL: PASS` |
| Pre-Commit | `.agents_factory`-Hooks rufen `preflight.py` | Worktree, Budgets, JSON, Links, Kanon, Belegpflicht, Commit-Kette, Verlauf, Auditformat |
| Abnahme | `python3 scripts/audit_pruefen.py --abnahme pr` bzw. `--abnahme merge` | Exit 0 nur ueber der Schwelle und ohne offenen Vorgaengerpunkt |
| Merge | `scripts/abnahme_merge.sh` | Gate, Abnahme, `--ff-only`, HEAD-Vergleich, Gate und Abnahme auf `main` erneut; Exit 1 unter der Schwelle |

`make gate` bricht beim ersten fehlgeschlagenen Schritt ab; ein einzelner
Teilbefehl ersetzt die Kette nicht. `WARN_OPEN` ist BLOCK, auch lokal; ein Lauf
ohne Bericht ist kein Lauf
([Preflight-Vertrag](../00-governance/preflight-contract.md)).

## Der lokale Lauf

`scripts/ci_lokal.sh` bricht beim ersten Fehler ab (`set -euo pipefail`), meldet
je Stufe `STUFE: FAIL (<befehl>)` und am Ende `CI_LOKAL: PASS`. Als erster
Schritt rechnet es das Buendel nach, damit ein Fremdobjekt in einem
Generatorordner nicht erst nach dem Build auffaellt.

| Stufe | Befehl | Was sie belegt |
|---|---|---|
| Buendel | `python3 scripts/patcher/patch_bundle.py --check` | Rekonstruktion, Erwartungsliste, Basis, Anker |
| Preflight | `python3 scripts/preflight.py` | Worktree, Budgets, JSON, Links, Kanon, Belegpflicht, Hotzone |
| Paritaetsvektor | `python3 scripts/parity.py --vector` | Kern-Hash, Save-Groesse, Save-Hash, Tick, Tag gegen `content/parity.json` |
| Goldwerte | `python3 scripts/golden.py --check` | Golden-Register gegen den gebauten Kern |
| Patch-Vertrag | `patch_tests`, `patch_check_tests`, `patch_validators_tests`, `patch_mirror_tests`, `patch_impact_tests` | Patch-Schema, Pfade, Validatoren, Spiegel, Impact |
| Red-Team | `python3 scripts/redteam.py` | jede Gegenprobe muss im Fehlerfall anschlagen |

`bash scripts/ci_lokal.sh visual` ergaenzt Atlas-Bau, Asset-Pruefung und
`compileall` fuer `scripts` und `preview`.

## Befund

`git ls-files` enthaelt keine Workflow- oder Pipeline-Datei. Das ist der
aktuelle Befund, nicht eine Momentaufnahme.

Historisch, bis 03.12.2026, lagen `.github/workflows/ci.yml`,
`.github/workflows/visual-assets.yml`, `.circleci/config.yml` und
`.circleci/test-suites.yml` im Baum. Gemessen am 01.12.2026 am Stand `c2dd387`
endeten Actions-Laeufe mit `startup_failure` ohne Job; ein Lauf am 29.11.2026
(`46246550331`) lief mit `failure`. Der CircleCI-Kontext `CircleCI Pipeline`
meldete am 01.12.2026 `error` ("No configuration was found in your project").
Keiner dieser Zustaende war je eine Abnahme. Die Dateien sind entfernt; die
Aussagen hier sind Historie und keine Beschreibung des heutigen Baums.

Ein Lauf, der vor dem ersten Job endet, hat keinen Schritt ausgefuehrt. Er ist
weder gruen noch rot, sondern ein Nichtlauf. Ein externer Status, der eine
fremde Umgebung beschreibt, ersetzt keinen Lauf im eigenen Baum.

## bewusste Grenze: kein Server-Gate

Weil der Nutzer Server-Gates ausgeschlossen hat, kann ein Push am
Abnahmeskript vorbei nicht mechanisch verhindert werden. Diese Grenze ist
akzeptiert und benannt, kein offenes Finding:

- Der Merge nach `main` laeuft ausschliesslich ueber `scripts/abnahme_merge.sh`.
- Ein Merge von Hand oder ein Push ohne dieses Skript ist ein Verstoss gegen
  den Auditvertrag, nicht ein vom Werkzeug verhinderter Fall.
- Der Auditbericht fuehrt diesen Punkt als Grenze mit Beleg, nicht als A-NN.
- Die Mutationsmatrix braucht `host/build/where-we-are-host`. Fehlt der
  Host-Build, meldet das Gate `TOOLCHAIN_REQUIRED` und faehrt nur die zehn
  Gegenproben; ein stilles PASS gibt es nicht.
- Der Lauf braucht `make`, `cc`, `python3` und `node`. Fehlt ein Werkzeug,
  bricht die betroffene Stufe mit Exit ungleich 0 ab und nennt es; sie wird
  nicht als bestanden gemeldet.
- `AUS-011` bleibt offen: `parity.py --check` ist rot, solange der Render-Beleg
  vom alten Kern stammt. Das Gate prueft deshalb den Vektor
  (`parity.py --vector`) und den Vertrag (`check_contract`), nicht die
  Bilddigests. Die Abweichung ist eine Ausnahme mit ID, kein stilles PASS.
- Ohne X11 und GL laeuft hier kein Host. Die Pruefungen `verify_m1` bis
  `verify_m34_visible` sind nicht ausfuehrbar; ein fehlender Host-Lauf ist eine
  Umgebungsgrenze und kein gruenes Ergebnis.
- Der Lauf ersetzt keinen Bildbeleg aus der Engine. Was nicht gerendert wurde,
  gilt nicht als geprueft.

## Aenderung

Eine Wiedereinfuehrung von CI ist eine neue Entscheidung mit eigenem Befund und
eigenem Audit. Sie wird nie Gate: autoritativ bleibt der lokale Pre-Commit, weil
nur er im selben Baum mit demselben Beleg laeuft. Aendert sich der Befund, wird
diese Datei mit neuem Datum und neuer Messung ersetzt, nicht ergaenzt.
