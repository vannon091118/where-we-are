# Regeln und ihre Mechanik

Stand nach der Umsetzung. Dieses Dokument nennt je Befund den Mechanismus, der
ihn heute traegt, und den Beleg, der ihn zeigt. Was keine Mechanik hat, steht
als Grenze da und nicht als erledigt.

## Pruefmethode

- Gelesen: `AGENTS.md`, `CLAUDE.md`, `docs/00-governance/`, `config/`,
  `.agents_factory/` samt Rollen, Jobs, Hooks und Vertrag.
- Gefahren: `python3 scripts/preflight.py` vor und nach der Umsetzung,
  `python3 scripts/*.py --self-test` je Stufe, `node --check` ueber die
  Runtime, `node .agents_factory/ci/test/commit-msg-e2e.mjs`, `make hooks`,
  `node .agents_factory/ci/doctor.mjs`.
- Negative Probe: `core.hooksPath` entfernt, Preflight erneut gestartet. Der
  Lauf meldet `BLOCK` mit der Aktion `make hooks`, danach wurde der Pfad
  wiederhergestellt.
- Nicht ausgefuehrt: echter Modellauf, CircleCI, Windows, Bildbeleg. Das bleibt
  als Grenze markiert.

## Der Stand in einem Satz

Jede Regel, die ohne Sonderumgebung pruefbar ist, hat jetzt eine Stufe in
Preflight oder im `pre-commit`-Hook. Die verbleibenden Luecken sind
Umgebungsgrenzen: GitHub-Merge-Commits, die Shell eines Host-Subagenten, Belege
mit Host und Bildschirm und ein Modellauf ohne Schluessel.

## Die Kette

1. `pre-commit` prueft den Checkpoint und ruft danach `scripts/preflight.py`.
2. `commit-msg` prueft Autor, Committer, Subjekt, Changelog und die verbotenen
   Zeilen; Merge- und Revert-Nachrichten sind von der Body-Pflicht befreit.
3. Preflight prueft Dateien, Syntax, Kanon, Hotzone, Inhaltsvertraege,
   Entscheidungen, Doc-IDs und danach die neuen Stufen.
4. `make gate` ist die versionierte Kette aus Preflight, Paritaet und
   Goldwerten; `make hooks` richtet die Hooks in einem frischen Klon ein.

## Befunde und ihr Traeger

| Befund | Stand | Mechanismus | Beleg |
|---|---|---|---|
| Identitaet und Body | mechanisch | `commit-msg`, `preflight_hooks` | sechs Faelle im Hook-Test, Identitaetsblock in Preflight |
| Stilvertrag | mechanisch | `style_check.run` in Preflight | echter Fund `Laden`, danach behoben |
| Pipeline und `Last run` | mechanisch | `preflight_pipeline` | Rueckwaerts- und Checkpoint-Pruefung |
| Werkbank ohne Pruefung | mechanisch | `preflight_werkbank` | JSON, `node --check`, 22 Rollen und 22 Vorlagen |
| Prozessgrenze | Doku korrigiert | Rolle `preflight` entfernt | Pipeline-Rollenliste, `AGENTS.md` Regel 0b |
| Timeout-Widerspruch | Doku korrigiert | Regel 0c trennt Agenten und Gate | `AGENTS.md`, `preflight-contract.md` |
| Belegpflicht | mechanisch | `config/evidence-map.json`, `preflight_evidence` | 25 Verifier inventarisiert, 5 Pflichtpaare |
| Zahlen im Code | mechanisch | `kernel_capacity` liest die C-Enums | 337 auf 332 Code-Zeilen, keine Literale |
| CI-Gate | versioniert | `make gate` | `ci-gates.md`, Makefile |
| Preflight-Einstieg | mechanisch | Python kanonisch, `pre-commit` ruft ihn | Hook-Datei, Vertrag |
| Doc-IDs | mechanisch im Diff | `check_new_comment_ids` | Selbsttest mit temporaerem Repo |
| Owner | mechanisch | `preflight_owners` gegen Systeminventar | Selbsttest und echter Lauf |
| Zustandsmaschinen | ehrlich inaktiv | Bericht nennt leere Kategorien | Berichtszeile `inaktiv` |
| WARN ohne Produzenten | mechanisch geprueft | `warnings_model.validate` | Schema, Datum, eindeutiger Treffer |
| Regel 12 | lokale Praxis | kein Gate, so benannt | `AGENTS.md` |
| Doku-Drift | korrigiert | eine Rangliste, Index vollstaendig | `AGENTS.md`, `INDEX.md` |

## Die neuen Stufen

| Stufe | Modul | Blockt bei |
|---|---|---|
| Hooks und Identitaet | `preflight_hooks` | fehlendem `core.hooksPath`, fehlender Hookdatei, fremder Identitaet |
| Werkbank | `preflight_werkbank` | kaputtem JSON, Syntaxfehler, Rolle ohne Vorlage oder Vorlage ohne Rolle |
| Stil | `style_check.run` | verbotenem Begriff, Dublette ueber beide Quellen, undokumentiertem Platzhalter |
| Pipeline | `preflight_pipeline` | fallender ID, Aenderung bei offenem Checkpoint, ID aelter als das Archiv |
| Belege | `preflight_evidence` | Verifier ohne Inventar, Quelle ohne Pflichtbeleg |
| Owner | `preflight_owners` | Owner, der nicht im Systeminventar steht |
| Doc-IDs im Diff | `preflight_docids` | Regelzitat ohne registrierte ID |

Jede Stufe hat einen Selbsttest und laeuft ohne Netz. Fehlt die Umgebung, ist
das eine benannte Blockade, kein stilles Ueberspringen.

## Was der Stilvertrag jetzt wirklich prueft

Ein Wortvorrat in `config/style-terms.json`, ein gemeinsames
`seen-texts`-Verzeichnis ueber `content/strings.json` und `preview/`, keine
Behauptung ohne Pruefung. Der erste Lauf fand sofort einen echten Verstoss:
`Laden` stand in beiden Quellen. Der Beleg dafuer war der Exit-Code 1 mit
beiden Pfaden; behoben ist er durch einen eigenen Slot-Text in der
Vorschau, nicht durch eine Ausnahme im Pruefer.

## Die Zahlen

`23`, `11` und `32` standen als Literale in Python, zusaetzlich zu den
C-Enums und den JSON-Dateien. Jetzt liest `kernel_capacity` die drei Werte aus
`simcore/include/simcore_types.h`; fehlt ein Muster, gibt es genau eine
Blockade und keine geratenen Vergleiche. Drei Quellen sind damit auf zwei
reduziert: C-Enum und Inhalt, mit einer Pruefung dazwischen.

## Belege ohne Host

`config/evidence-map.json` inventarisiert jeden Verifier mit Umgebung,
Aufrufort, Owner und Grund. Fehlt ein Eintrag, blockt Preflight. Fuer fuenf
Paare gilt zusaetzlich: aendert sich die Quelle, muss der Beleg im selben
Aenderungssatz stehen. Was nur mit Host und Bildschirm laeuft, steht als
solches im Inventar und wird nicht als gelaufen behauptet.

## Grenzen, die bleiben

- **GitHub-Merge-Commits:** Der lokale Hook erreicht sie nicht. Die Identitaet
  im PR ist eine Pflicht am Text, keine Mechanik.
- **Host-Subagenten:** Ausserhalb des Werkbank-Runners hat ein Agent seine
  eigene Shell. Der Guard wirkt im Runner, nicht in der Umgebung.
- **Bildbelege:** Die Verifier brauchen Host, teils X11. Sie sind inventarisiert
  und gebunden, nicht ueberall ausfuehrbar.
- **Modellauf:** Ohne Schluessel kein echter Lauf. `doctor.mjs` meldet
  `SCHLUESSEL=0`; die Werkbank-Rollen sind damit nicht startbar. Statt ihrer
  liefen sechs parallele Subagenten fuer die Pakete, das ist der dokumentierte
  Ersatz, kein stiller Verzicht.

## Pruefprotokoll dieses Stands

- `python3 -m py_compile scripts/*.py`: Exit 0.
- Zehn Selbsttests der Preflight-Module: Exit 0.
- `node --check` ueber `checkpoint.mjs` und `pipeline.mjs`: Exit 0.
- `commit-msg-e2e.mjs`: sechs Faelle, Exit 0.
- `make hooks`: Hooks aktiv, `COMMIT.OK` leer, fuenf Hook-Dateien erkannt.
- `python3 scripts/preflight.py`: `PASS`, Exit 0, Build, C-Tests, SSOT,
  Paritaet und Goldwerte gruen.
- Negative Probe ohne `core.hooksPath`: `BLOCK`, Exit 1, Meldung mit
  Reparaturweg.
- Selbsttest-Zwischenfall: Der erste Commit-Versuch liess den Doc-ID-Selbsttest
  im Hauptbaum committen (Commit `Basis`, Committer `Test <t@example.org>`),
  weil die Testumgebung nicht hermetisch war. Commit zurueckgerollt, Test
  scrubbt jetzt die Git-Umgebung und vergleicht `rev-parse --show-toplevel`
  mit dem Temp-Pfad, bevor er schreibt. Preflight hat den Unfall sofort
  gemeldet (`Commit-Identitaet user.name=Test statt VANNON091118`); die
  Identitaetspruefung hat also gegriffen, nur eben nachtraeglich. Der Fall
  steht hier, weil er die Grenze zeigt: ein Selbsttest, der schreibt, ist
  kein Selbsttest.

## Offene Entscheidungen

- Der Merge in `main` wartet auf das Audit-Urteil; die PR nennt den Zustand.
- `build/`-Artefakte und Laufdaten bleiben gitignored; sie sind kein Beleg.
