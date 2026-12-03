# Gate: lokal, ein Befehl

Stand 03.12.2026. Es gibt genau ein Gate: `bash scripts/ci_lokal.sh`. GitHub Actions und CircleCI sind entfernt;
`.github/workflows/` und `.circleci/` liegen nicht mehr im Baum. Dort standen
`ci.yml`, `visual-assets.yml`, `config.yml` und `test-suites.yml`. Zwei der
Actions-Laeufe endeten als Nichtlauf (`startup_failure`, keine Jobs), der
CircleCI-Status war ein Abbild einer fremden Umgebung. Keiner der beiden war
autoritativ, keiner blockte einen Merge.

## Befund

| Pruefung | Quelle | Ergebnis |
|---|---|---|
| Actions-Check-Runs auf `main` | Commit-Check-Runs, 01.12.2026 | `total_count: 0` |
| Letzte zwei Actions-Laeufe | Workflow-Laeufe | `conclusion: startup_failure`, keine Jobs |
| Commit-Status `ci/circleci: build-and-test` | Commit-Status, 01.12.2026 | `state: success` |
| Lokales Gate | `bash scripts/ci_lokal.sh` | Exit 0 aus demselben Baum |

Ein Lauf, der vor dem ersten Job endet, hat keinen Schritt ausgefuehrt. Er ist
weder gruen noch rot, sondern ein Nichtlauf. Ein externer Status, der eine
fremde Umgebung beschreibt, ersetzt keinen Lauf im eigenen Baum.

## Was daraus folgt

1. Externe CI ist kein Gate und wird nicht ersetzt. Es gibt keinen Badge, keinen
   Host-Runner und keine Pipeline-Definition ausserhalb des Repositories.
2. Das Gate ist ein Bash-Skript im Baum. Wer den Stand pruefen will, fuehrt es
   aus; das Ergebnis ist der Exit-Code, nicht ein Haekchen auf einer Webseite.
3. Aendert sich der Befund, wird diese Datei mit neuem Datum und neuer Messung
   ersetzt, nicht ergaenzt.

## Der lokale Lauf

`scripts/ci_lokal.sh` bricht beim ersten Fehler ab (`set -euo pipefail`) und
meldet am Ende `CI_LOKAL: PASS`.

| Stufe | Befehl | Was sie belegt |
|---|---|---|
| Preflight | `python3 scripts/preflight.py` | Worktree, Budgets, JSON, Links, Kanon, Belegpflicht, Hotzone |
| Paritaetsvektor | `python3 scripts/parity.py --vector` | Kern-Hash, Save-Groesse, Save-Hash, Tick, Tag gegen `content/parity.json` |
| Goldwerte | `python3 scripts/golden.py --check` | Golden-Register gegen den gebauten Kern |
| Patch-Vertrag | `patch_tests`, `patch_check_tests`, `patch_validators_tests`, `patch_mirror_tests`, `patch_impact_tests` | Patch-Schema, Pfade, Validatoren, Spiegel, Impact |
| Red-Team | `python3 scripts/redteam.py` | jede Gegenprobe muss im Fehlerfall anschlagen |

`bash scripts/ci_lokal.sh visual` ergaenzt Atlas-Bau, Asset-Pruefung und
`compileall` fuer `scripts` und `preview`.

## Grenzen

- Die Mutationsmatrix braucht `host/build/where-we-are-host`. Fehlt der Host-Build,
  meldet das Gate `TOOLCHAIN_REQUIRED` und faehrt nur die zehn Gegenproben; ein
  stilles PASS gibt es nicht.
- Der Lauf braucht `make`, `cc`, `python3` und `node`. Fehlt ein Werkzeug,
  bricht die betroffene Stufe mit Exit ungleich 0 ab und nennt es; sie wird
  nicht als bestanden gemeldet.
- `AUS-011` bleibt offen: `parity.py --check` ist rot, solange der Render-Beleg
  vom alten Kern stammt. Das Gate prueft deshalb den Vektor
  (`parity.py --vector`) und den Vertrag (`check_contract`), nicht die
  Bilddigests. Die Abweichung ist eine Ausnahme mit ID, kein stilles PASS.
- Der Lauf ersetzt keinen Bildbeleg aus der Engine. Was nicht gerendert wurde,
  gilt nicht als geprueft.
