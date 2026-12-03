# Gate: lokal im Pre-Commit

Stand 03.12.2026. Autoritativ sind die Pruefungen, die der Pre-Commit-Hook
lokal ausfuehrt: `preflight.py` mit Build, Kern-Tests, Paritaet und Goldwerten,
gebunden an einen passenden `config/run-evidence.json`. Weder GitHub Actions
noch CircleCI sind autoritativ; sie spiegeln hoechstens dieselbe Kette in einer
fremden Umgebung. Ein gruener CI-Status ist kein Ersatz fuer einen lokalen
Lauf, ein roter CI-Status hebt einen lokalen PASS nicht auf. Diese Datei haelt
Befund, Folgen und Grenzen fest.

Eine Ausnahme gibt es nicht: GitHub Actions und CircleCI bleiben ausserhalb
des Ablaufs. Der Merge nach `main` laeuft ausschliesslich ueber
`scripts/abnahme_merge.sh` im lokalen Arbeitsbaum; das Skript ruft
`python3 scripts/audit_pruefen.py --abnahme merge` und bricht bei Exit 1 ab.
Damit ist die Schwelle lokal erzwungen, ohne einen zweiten Lauf im Netz.

## Befund

Gemessen am 01.12.2026 am Stand `c2dd387` (Merge von PR #80, `main`):

| Prüfung | Quelle | Ergebnis |
|---|---|---|
| Actions-Check-Runs auf `main` | Commit-Check-Runs | `total_count: 0` |
| Actions-Läufe im Repository | Workflow-Läufe | `total_count: 272` |
| Letzte zwei Läufe (Push `c2dd387`, PR `f0d5852`) | dieselbe Quelle | `conclusion: startup_failure`, `path: BuildFailed`, `name` leer, `status: completed`, keine Jobs |
| Commit-Status `ci/circleci: build-and-test` auf `c2dd387` | Commit-Status | `state: success`, 01.12.2026 00:55:31Z |

Ein Lauf, der vor dem ersten Job endet, hat keinen Schritt ausgeführt. Er ist
weder ein grüner noch ein roter Beleg, sondern ein Nichtlauf. Die Ursache ist
nicht diagnostiziert; es gibt keinen Reparaturversuch.

Historisch lief Actions einmal wirklich: Lauf `46246550331` am 29.11.2026 auf
`ci/smarter-testing` endete mit `failure` und echten Jobs. Danach kippte der
Befund auf `startup_failure`; seitdem ist jeder Lauf ein Nichtlauf.

## Was daraus folgt

1. `startup_failure` blockiert keinen Merge und zählt nicht als Fehlschlag. Es
   gibt keinen Workaround im Workflow, nur die Feststellung.
2. `.github/workflows/ci.yml` und `.github/workflows/visual-assets.yml` bleiben
   im Baum, gelten aber nicht als Abnahme. Ein grüner Haken dort ist nicht
   erwartbar; ein fehlender ist keine Regression.
3. Der Befund ist eine Momentaufnahme. Ändert sich der Zustand, wird diese Datei
   mit neuem Datum und neuer Messung ersetzt, nicht ergänzt.

## Nachtrag 03.12.2026: Pipeline versioniert

Der GitHub-App-Kontext `CircleCI Pipeline` stand am PR #108 auf `error` mit
"No configuration was found in your project", weil im Repository keine
`.circleci/config.yml` lag. Die Pipeline-Definition lebte nur im
CircleCI-Projekt und war damit weder versioniert noch nachpruefbar.

Seit dem 03.12. liegt `.circleci/config.yml` im Baum. Der Workflow heisst
`build-and-test`, richtet Identitaet und Hooks ein (`run.mjs --init`) und
fuehrt `make gate` aus: Preflight (Build, Kern-Tests, SSOT, alle Pflichtstufen)
und danach `parity.py --check` und `golden.py --check`. Damit ist derselbe
Lauf lokal und in CircleCI definiert; die frueheren Aussagen "keine
`config.yml` im Baum" sind ueberholt.

## Verbindliches Gate

Eine Stufe, lokal, vor dem Commit. Alles andere ist Beobachtung.

| Stufe | Was zählt | Beleg |
|---|---|---|
| Lokal, autoritativ | `pre-commit` ruft `preflight.py`: Kern bauen und testen, Parität, Goldwerte, SSOT, Belegpflicht, Commit-Kette | Exit 0 und Bericht aus demselben Baum, vor dem Commit |
| Beleg | `config/run-evidence.json` mit `stand` ueber den Arbeitsstand | `pre-commit` blockt ohne passenden Beleg; `--stempel` erneuert ihn; auf sauberem Baum prueft Preflight die Commit-Kette |
| Beobachtung | CircleCI `ci/circleci: build-and-test` und GitHub Actions | Kein Gate: gleicher Befehl, andere Umgebung; ein Ausfall dort blockt keinen Commit und keinen Merge |

`make gate` ist die versionierte Kette; der `pre-commit`-Hook führt Preflight
zusätzlich bei jedem Commit aus. Voraussetzung ist `make hooks`: ohne Hooks
und Identitaet blockt Preflight absichtlich, auch auf einem frischen Klon. Die
Einzelbefehle, die `make gate` bündelt:

```bash
make -C cpp-core clean all
./cpp-core/build/test_simcore          # Kern-Tests, 0 Fehlschläge
python3 scripts/preflight.py           # PASS oder WARN_ACCEPTED
python3 scripts/parity.py --check      # coreHash gebunden
python3 scripts/golden.py --check      # keine Kernaenderung ohne Goldwechsel
python3 scripts/verify_ssot.py         # eine Uhr, ein Normalizer, eine Ration
```

`make gate` bricht beim ersten fehlgeschlagenen Schritt ab; ein einzelner
Teilbefehl ersetzt die Kette nicht. `WARN_OPEN` ist BLOCK, auch lokal; ein Lauf
ohne Bericht ist kein Lauf
([Preflight-Vertrag](../00-governance/preflight-contract.md)). Die
Preview-Prüfung `POST /api/edge` mit Seed 20261128 meldet zuletzt 66/66 Checks;
sie ist kein Kern- und kein Host-Beleg ([Teststrategie](testing-strategy.md)).

## Grenzen

- `.circleci/test-suites.yml` beschreibt die Suite `simcore` (Testatome plus
  JUnit-Ausgabe); `.circleci/config.yml` ruft sie nicht auf, weil `make gate`
  die Kern-Tests direkt ausfuehrt. Beide Dateien liegen im Baum und sind
  versioniert; die Pipeline-Definition ist damit nachpruefbar.
- `visual-assets.yml` wäre der einzige Ort mit Raylib, Xvfb und Chromium. Weil
  der Workflow nicht startet, gibt es keinen CI-Beleg für Host, Dach-LOD oder
  Bildmatrix; diese Läufe bleiben lokal und auf der Referenzmaschine.
- Der CircleCI-GitHub-App-Kontext `CircleCI Pipeline` meldete am 01.12.2026
  `error` ("No configuration was found in your project"), weil im Repo keine
  `.circleci/config.yml` lag. Seit dem 03.12. ist die Konfiguration versioniert;
  der Befund entfaellt. Weder dieser Kontext noch `build-and-test` ist ein
  Gate; autoritativ bleibt der lokale Pre-Commit.
- Ohne X11 und GL läuft hier kein Host. Die Prüfungen `verify_m1` bis
  `verify_m34_visible` sind nicht ausführbar; ein fehlender Host-Lauf ist eine
  Umgebungsgrenze und kein grünes Ergebnis.
- Die S4-Beleg-Hashes sind nicht nachrechenbar, weil der Runner entfernt wurde;
  das bleibt im [M3.4-Beleg](m34-visible-evidence.md) offen.

## Änderung

Eine Reaktivierung von Actions oder eine neue CI-Stufe ist eine neue
Entscheidung mit eigenem Befund. Sie wird nie Gate: autoritativ bleibt der
lokale Pre-Commit, weil nur er im selben Baum mit demselben Beleg laeuft.
