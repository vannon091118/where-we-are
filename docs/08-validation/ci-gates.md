# Gate: lokal im Pre-Commit, kein CI

Stand 03.12.2026. Autoritativ sind ausschliesslich die Pruefungen, die lokal im
selben Baum laufen: `preflight.py` mit Build, Kern-Tests, Paritaet, Goldwerten
und Auditabnahme, gebunden an einen passenden `config/run-evidence.json`.

Es gibt kein CI-Gate und keine CI-Konfiguration im Baum. GitHub Actions,
CircleCI, GitLab CI und vergleichbare Server-Pipelines sind ausgeschlossen
(Nutzerentscheidung, 03.12.2026); es liegt keine Workflow-, Pipeline- oder
CI-Konfigurationsdatei im Repository. `git ls-files` ist der Beleg dafuer.

## verbindliches Gate

Eine Stufe, lokal, vor dem Commit. Alles andere ist keine Abnahme.

| Stufe | Was zaehlt | Beleg |
|---|---|---|
| Lokal, autoritativ | `pre-commit` ruft `preflight.py`: Kern bauen und testen, Paritaet, Goldwerte, SSOT, Belegpflicht, Commit-Kette, Verlauf, Auditformat | Exit 0 und Bericht aus demselben Baum, vor dem Commit |
| Beleg | `config/run-evidence.json` mit `stand` ueber den Arbeitsstand | `pre-commit` blockt ohne passenden Beleg; `--stempel` erneuert ihn |
| Abnahme | `python3 scripts/audit_pruefen.py --abnahme pr` bzw. `--abnahme merge` | Exit 0 nur ueber der Schwelle und ohne offenen Vorgaengerpunkt |
| Merge | `scripts/abnahme_merge.sh` | Gate, Abnahme, `--ff-only`, HEAD-Vergleich, Gate und Abnahme auf `main` erneut; Exit 1 unter der Schwelle |

`make gate` ist die versionierte Kette; der `pre-commit`-Hook fuehrt Preflight
zusaetzlich bei jedem Commit aus. Voraussetzung ist `make hooks`: ohne Hooks
und Identitaet blockt Preflight absichtlich, auch auf einem frischen Klon.

```bash
make -C cpp-core clean all
./cpp-core/build/test_simcore          # Kern-Tests, 0 Fehlschlaege
python3 scripts/preflight.py           # PASS oder WARN_ACCEPTED
python3 scripts/parity.py --check      # coreHash gebunden
python3 scripts/golden.py --check      # keine Kernaenderung ohne Goldwechsel
python3 scripts/verify_ssot.py         # eine Uhr, ein Normalizer, eine Ration
```

`make gate` bricht beim ersten fehlgeschlagenen Schritt ab; ein einzelner
Teilbefehl ersetzt die Kette nicht. `WARN_OPEN` ist BLOCK, auch lokal; ein Lauf
ohne Bericht ist kein Lauf
([Preflight-Vertrag](../00-governance/preflight-contract.md)).

## bewusste Grenze: kein Server-Gate

Weil der Nutzer Server-Gates ausgeschlossen hat, kann ein Push am
Abnahmeskript vorbei nicht mechanisch verhindert werden. Diese Grenze ist
akzeptiert und benannt, kein offenes Finding:

- Der Merge nach `main` laeuft ausschliesslich ueber `scripts/abnahme_merge.sh`.
- Ein Merge von Hand oder ein Push ohne dieses Skript ist ein Verstoss gegen
  den Auditvertrag, nicht ein vom Werkzeug verhinderter Fall.
- Der Auditbericht fuehrt diesen Punkt als Grenze mit Beleg, nicht als A-NN.

## Befund

`git ls-files` enthaelt keine Workflow- oder Pipeline-Datei; `kein_ci()` in
`scripts/audit_bericht.py` blockt Preflight und Abnahme, sobald eine auftaucht.
Das ist der aktuelle Befund, nicht eine Momentaufnahme.

Historisch, bis 03.12.2026, lagen `.github/workflows/ci.yml`,
`.github/workflows/visual-assets.yml`, `.circleci/config.yml` und
`.circleci/test-suites.yml` im Baum. Gemessen am 01.12.2026 am Stand `c2dd387`
endeten Actions-Laeufe mit `startup_failure` ohne Job; ein Lauf am 29.11.2026
(`46246550331`) lief mit `failure`. Der CircleCI-Kontext `CircleCI Pipeline`
meldete am 01.12.2026 `error` ("No configuration was found in your project").
Keiner dieser Zustaende war je eine Abnahme. Die Dateien sind entfernt; die
Aussagen hier sind Historie und keine Beschreibung des heutigen Baums.

## Grenzen der Umgebung

- Ohne X11 und GL laeuft hier kein Host. Die Pruefungen `verify_m1` bis
  `verify_m34_visible` sind nicht ausfuehrbar; ein fehlender Host-Lauf ist eine
  Umgebungsgrenze und kein gruenes Ergebnis.
- Die S4-Beleg-Hashes sind nicht nachrechenbar, weil der Runner entfernt wurde;
  das bleibt im [M3.4-Beleg](m34-visible-evidence.md) offen.

## Aenderung

Eine Wiedereinfuehrung von CI ist eine neue Entscheidung mit eigenem Befund
und eigenem Audit. Sie wird nie Gate: autoritativ bleibt der lokale
Pre-Commit, weil nur er im selben Baum mit demselben Beleg laeuft.
