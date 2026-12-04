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
- Nicht ausgefuehrt: echter Modellauf, Windows, Bildbeleg. Das bleibt als
  Grenze markiert; CI ist keine Grenze mehr, sondern entfernt (kein Server-Gate).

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

### Standfassung der Kette

`config/run-evidence.json` traegt `arbeit.standVersion`. Der Stempel schreibt
sie mit (`STAND_VERSION = 3`), und die Commit-Kette beginnt beim ersten Commit
der ersten Elternkette, der diese Fassung traegt. Merge-Commits sind davon
ausgenommen: ihr Beleg entsteht auf dem Zweig gegen dessen Kopf, nicht gegen den
ersten Elternteil. Als Kettenanfang gewaehlt blocken sie sich selbst — genau das
passierte auf `main` nach dem Merge von #118 (`ae6f84b`), und die Auswahl
ueberspringt sie deshalb. Grund: Belege vor dieser
Fassung wurden mit dem kombinierten Diff eines Merges gebildet; der heutige
Vergleich gegen den ersten Elternteil ergibt fuer sie zwangslaeufig einen
anderen Stand. Diese Commits liegen vor dem Anfang der Kette und werden nicht
geprueft; sie werden auch nicht als gruen gemeldet, sondern gar nicht erst
erfasst. Ein Commit mit aelterem Beleg in der laufenden Kette blockt weiterhin,
weil die Kette ihn nur ab dem ersten versionierten Commit sieht.

Beim ersten Lauf auf `main` nach dem Merge von #108 (`31021ea`) blockte die
Kette den historischen Merge `b532fb7` mit "stand passt nicht": genau dieser
Fall. Die Reparatur ist die Standfassung, nicht ein Freispruch fuer den alten
Commit. Der Beleg von `31021ea` traegt noch keine Fassung; der erste Commit mit
`standVersion: 2` auf `main` ist der Anfang der Kette.

## Befunde und ihr Traeger

| Befund | Stand | Mechanismus | Beleg |
|---|---|---|---|
| Identitaet und Body | mechanisch | `commit-msg`, `preflight_hooks` | sechs Faelle im Hook-Test, Identitaetsblock in Preflight |
| Stilvertrag | mechanisch | `style_check.run` in Preflight | echter Fund `Laden`, danach behoben |
| Pipeline und `Last run` | mechanisch | `preflight_pipeline` | Rueckwaerts-, Checkpoint- und Archivpruefung |
| Beleg je Arbeitsstand | mechanisch | `config/run-evidence.json` | Ersatzbeleg mit Werkzeug-Ergebnis, Datum muss heute sein |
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

`config/evidence-map.json` inventarisiert jeden Verifier mit Umgebung, Gate,
Owner und Grund. Das Gate ist ein Token, kein Freitext: `preflight+ci`,
`make:<ziel>` mit existierendem Make-Ziel, oder `extern:host`,
`extern:ohne-host`, `extern:browser`, `extern:ci`. Fehlt ein Eintrag, ist das
Token ungueltig oder das Make-Ziel unbekannt, blockt Preflight. Fuer fuenf
Paare gilt zusaetzlich: aendert sich die Quelle, muss der Beleg im selben
Aenderungssatz stehen. Verifier ausserhalb des Gates zaehlt der Bericht; sie
werden nicht als gelaufen behauptet.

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

## Beleg je Arbeitsstand

Ein Commit mit Aenderungen braucht einen Beleg: `config/run-evidence.json`
nennt entweder einen Lauf (`art: factory`, dann muessen Archiv, Manifest-Status
und Checkpoint passen) oder einen Ersatz (`art: ersatz`, dann Grund,
Werkzeug-Ergebnis und Agentenliste). Der Beleg gilt fuer genau einen Stand:
`stand` ist der SHA-256 ueber Pfad und Inhalts-Hash jeder Aenderung, die
Belegdatei ausgenommen. Der Git-Index zaehlt bewusst nicht mit, sonst
zerbraeche derselbe Stand zwischen `--stempel` und `pre-commit`. `python3
scripts/preflight_run_evidence.py --stempel` schreibt Datum und Hash; jede
weitere Aenderung macht ihn ungueltig. Die Stufe sieht den ungefilterten
Git-Status, also auch `.agents_factory/**`; die Werkbank kann sich nicht
selbst ausnehmen. Dieser Stand traegt `doctor.mjs -> SCHLUESSEL=0` als
Ergebnis und sieben Agentenpakete. Grenze: `factory` ist in einem frischen
Klon nicht belegbar, weil das Archiv gitignored ist; dort bleibt nur `ersatz`.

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
- Erstes Audit: 6,75/10. Danach kam der Belegzwang je Arbeitsstand, die
  Wortgrenzen in der Doc-ID-Regel (Mehrzahl trifft, `kanonisch` nicht,
  Docstrings zaehlen) und Gate-Token statt Freitext in der Beleg-Map.
- Negative Proben danach: ohne `config/run-evidence.json` blockt Preflight
  mit `Arbeitsstand ohne Beleg`; `# Regeln gelten.` und `"""Kanon gilt."""`
  blocken mit `Regelzitat ohne genau eine Doc-ID`; beide Proben wurden
  zurueckgenommen, der Baum ist sauber.
- Zweites Audit: 6,5/10. Beanstandet wurden der tages- statt standgebundene
  Beleg, die Ausnahme der Werkbank von ihrer eigenen Regel, der Bypass
  `/* Regel 7 gilt. */`, fehlende Doku des Mechanismus und die Ueberladung
  der Pipeline-Stufe. Danach: eigene Stufe `preflight_run_evidence` mit
  Stand-Hash, ungefilterter Git-Status, Blockkommentare im Regelzwang,
  `gitquery` als einziger Git-Zugriff, `run-evidence` in AGENTS.md,
  Preflight-Vertrag, ci-gates und README.txt.
- Proben nach dem zweiten Audit: Aenderung an `.agents_factory/roles/basher.txt`
  blockt mit `stand passt nicht`; `/* Regel 7 gilt. */` blockt; der Baum ist
  sauber, der Stempel steht.
- Drittes Audit: 6,75/10. Beanstandet: die Belegdatei nahm sich selbst aus,
  der Hash beschrieb den Arbeitsbaum statt den Index, `--no-verify` war
  nirgends benannt, und ci-gates behauptete eine Blockade, die auf sauberem
  Baum nicht stattfand. Danach: Index-Inhalt statt Arbeitsbaum,
  Belegdatei als Pruefling, Commit-Kette statt nur HEAD, `--no-verify` im
  Preflight-Vertrag, ci-gates korrigiert.
- Viertes Audit: 6,25/10. Beanstandet: Commit-Beleg pruefte nur den Hash,
  nicht die Felder; Datum gegen heute statt gegen das Commit-Datum; der
  Ein-Datei-Fall hat den Hash der leeren Menge. Danach ruft der Commit-Pfad
  dieselbe Feldpruefung, und die Hash-Pruefung entfaellt, wenn nur die
  Belegdatei haengt.
- Fuenftes Audit: 6/10. Bewiesen: ein reiner Code-Commit per `--no-verify`
  ohne Belegdatei kam auf sauberem Baum durch, weil nur HEAD geprueft wurde.
  Danach prueft die Stufe die ganze erste Elternkette seit dem ersten
  Stand-Beleg: jeder Commit mit Code braucht einen Beleg, Merges und die
  Historie davor bleiben aussen vor.
- Sechstes Audit: 6/10. Bewiesen: ein `--no-ff`-Merge eines Seitenzweigs
  umging die Belegpflicht, weil die Stufe nur die erste Elternkette sah.
  Danach laeuft sie ueber alle Commits seit der Basis und zieht nur ab, was
  vor der Gabelung zu `main` gehoerte; der Seitenzweig-Commit wird gemeldet.
  Die beiden Doku-Saetze zum alten HEAD-Mechanismus sind korrigiert.
- Rebase: der Branch wurde auf `ffd2bd6` gehoben, den Merge von `main`, den
  ein anderer Zugriff erzeugt hatte. Der erste Push danach wurde abgelehnt;
  erst der Rebase machte den Stand pushbar.
- Zwischenfall: der neue Repo-Selbsttest erbte beim Hook-Lauf `GIT_DIR` und
  committete zwei Probe-Commits in den Hauptbaum; HEAD stand kurz auf
  "nur Beleg"/"Code ohne Beleg", der Index war leer. Der Arbeitsbaum wurde
  gesichert, dann `git reset --hard a7d3a19`; der Selbsttest scrubbt jetzt
  `GIT_*` und laeuft auch unter gesetztem `GIT_DIR` ohne Nebenwirkung.
- Der erste Commit dieser Runde wurde vom `pre-commit`-Hook blockt: der Hash
  enthielt noch den Git-Zustand, und `git add` aendert ihn von `??` auf `A `.
  Damit war der Hook kein Dekor. Der Hash zaehlt jetzt nur Pfad und Inhalt;
  dieselbe Probe (stempeln, stagen, committen) laeuft durch.
- Selbsttest-Zwischenfall: Der erste Commit-Versuch liess den Doc-ID-Selbsttest
  im Hauptbaum committen (Commit `Basis`, Committer `Test <t@example.org>`),
  weil die Testumgebung nicht hermetisch war. Commit zurueckgerollt, Test
  scrubbt jetzt die Git-Umgebung und vergleicht `rev-parse --show-toplevel`
  mit dem Temp-Pfad, bevor er schreibt. Preflight hat den Unfall sofort
  gemeldet (`Commit-Identitaet user.name=Test statt VANNON091118`); die
  Identitaetspruefung hat also gegriffen, nur eben nachtraeglich. Der Fall
  steht hier, weil er die Grenze zeigt: ein Selbsttest, der schreibt, ist
  kein Selbsttest.

## Merge: geerbte Quellen und zwei Freigaben

Ein Merge bringt Aenderungen der anderen Seite mit. Die Belegpflicht prueft
sie nicht erneut: `preflight_evidence.geerbte` vergleicht den Arbeitsbaum mit
`MERGE_HEAD` und nimmt Pfade aus, die dort unveraendert stehen. Ohne diese
Ausnahme verlangte der Merge von `main` Belege fuer Dateien, die `main` selbst
schon belegt hat (`host/m1_commands.txt` und die drei raylib-Belege).

`golden.kernel_changed` zieht dieselbe Grenze: Kernpfade, die im Arbeitsbaum
unveraendert dem hereingemergten Elternteil entsprechen, zaehlen nicht als
Kernaenderung dieses Commits. Sie sind im Eltern-Commit belegt; ohne die
Ausnahme meldete `NO_EFFECT` einen Stand, der dort schon geprueft wurde
(gesehen beim Merge von #111: `simcore_views.h`, `world_commands.c` und der
Feldschutz kamen unveraendert von `main`). Eine neue Kernaenderung im Merge
selbst bleibt eine Aenderung und muss den Ergebnis-Hash bewegen.

Zwei Freigaben braucht ein Merge, der Content und Startzustand gleichzeitig
bewegt: `--authorization` deckt den Vertrag, `--start-authorization` den
Startzustand. Vorher nahm `golden.py` fuer beides dieselbe ID und konnte
deshalb nur eine der beiden Aenderungen binden; die zweite blockte.

Die Reihenfolge ist erzwungen, nicht empfohlen: die Freigaben muessen in HEAD
stehen, bevor `parity.py --write` und `golden.py --write` laufen. Ein Merge
mit neuem Content braucht deshalb einen Freigabe-Commit davor.

## Offene Entscheidungen

- PR #105 wurde am 03.12. um 07:02 von aussen auf `68a8b1a` gemerged, ohne
  dass ein Audit 10/10 vergeben hatte; der Branch war danach geloescht und
  wurde neu gepusht. `main` enthaelt damit `68a8b1a`, nicht die spaeteren
  Ketten-Fixes. Kein Merge durch den Agenten.
- Der Merge in `main` wartet auf ein Audit mit 10/10; die PR nennt den
  Zustand, nicht die Reihenfolge der Commits.
- `build/`-Artefakte und Laufdaten bleiben gitignored; sie sind kein Beleg.
