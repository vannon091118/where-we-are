# Regeln ohne Mechanik

Ein Durchsetzungsaudit der Governance, nicht der Spielmechanik. Geprüft wurde,
was eine Regel **behauptet**, was davon **maschinell** passiert und wo die Kette
nur aus Prosa besteht.

## Prüfmethode

- Gelesen: `AGENTS.md`, `CLAUDE.md`, alle Dateien in `docs/00-governance/`,
  `config/preflight.json`, `config/loc-limits.json`, `config/accepted-warnings.json`,
  `.agents_factory/README.txt`, `.agents_factory/contracts/output.json`,
  `.agents_factory/roles/preflight.txt`, die Hook-Dateien und die Workflows.
- Gelesen: jede Preflight-Stufe (`scripts/preflight*.py`, `warnings_model.py`,
  `style_check.py`), `guard.mjs`, `contract.mjs`, `hooks.mjs`.
- Ausgeführt: `python3 scripts/preflight.py` auf diesem Stand, vor jeder
  Änderung. Ergebnis `PASS`, Exit 0, Build und C-Tests grün. Die Prüfkette
  selbst ist also intakt; das Audit betrifft ihren Umfang, nicht ihren Zustand.
- Nicht ausgeführt: ein echter Modellauf, ein CircleCI-Lauf, ein Windows-Lauf,
  ein Bildbeleg. Alles dazu ist als Grenze markiert, nicht als Befund.

Priorität: **P0** = Regel existiert, Durchsetzung fehlt und ist maschinell
machbar. **P1** = Durchsetzung existiert, ist aber umgehbar oder
umgebungsabhängig. **P2** = Doku, Redundanz oder Standaussage falsch.

## Der Befund in einem Satz

Das Repository hat eine sehr gute Prüfmechanik für **Spielcode und Dokumente**
und praktisch keine für **das eigene Regelwerk**: Identität, Pipeline-Pflicht,
Belegpflicht, Prozessgrenze und Stilvertrag stehen als P0 im Text und haben
außerhalb eines freiwilligen Aufrufs keinen Auslöser.

## Die Kette, wie sie wirklich läuft

1. `preflight.py` sammelt Dateien (`collect_files`), misst LOC, sucht Marker,
   prüft Syntax, JSON, Markdown-Links, Index, Inhaltsverträge,
   Entscheidungsregister, Doc-IDs, genannte Pfade und startet dann Build,
   Parität, Goldwerte und SSOT.
2. `preflight.ps1` ist ein zehnzeiliger Wrapper um dieselbe Datei.
3. Git-Hooks prüfen **ausschließlich** den Workflow-Checkpoint
   (`Status.0`, `Status.1`, `COMMIT.OK`).
4. Ein versionierter CI-Workflow führt Build, SSOT und Langzeitläufe aus,
   aber **kein Preflight**.
5. Alles andere — `style_check.py`, die `verify_m*`-Belege, der Identitätszwang,
   die Pipeline-Pflicht — ruft niemand auf.

## Rangordnung: drei Fassungen derselben Hierarchie

`AGENTS.md` führt acht Ränge, `CLAUDE.md` führt fünf, `docs/00-governance/`
führt neun Dateien und lässt `style-contract.md` in seinem eigenen Index weg.
Die beiden Ranglisten widersprechen sich in Rang 4: `AGENTS.md` setzt
`agent-workflow.md` davor, `CLAUDE.md` überspringt ihn und hebt stattdessen
„den einen Vertrag“ auf vier. Wer nach `CLAUDE.md` arbeitet, liest den Ablauf
nie. Zusätzlich fehlt in `AGENTS.md` die Nummer 3 — die Regeln springen von 2
auf 4. Ein Regelwerk, das seine eigene Nummerierung verliert, ist keine
Ordnung, sondern ein Archiv.

## Durchsetzungsmatrix

| Regel | Soll-Mechanik laut Text | Ist-Mechanik | Verdikt |
|---|---|---|---|
| Identität und Body (P0) | jeder Commit, PR, Merge | kein Hook, kein Check | nur Prosa |
| Preflight vor/nach Änderung | `preflight.ps1` | Python-Aufruf, kein Automatismus | freiwillig |
| Preflight nicht vom Subagent | Regel 2 | Rolle `preflight` existiert weiter | Widerspruch |
| Kein Timeout (P0) | Runtime, Jobs, Kommandos | `preflight_build` nutzt `timeout=` | Widerspruch |
| Pipeline-Pflicht (P0) | Standardzyklus, Distill | kein Gate liest Läufe | nur Prosa |
| Prozessgrenze (P0) | technisch, promptunabhängig | nur im Werkbank-Runner | halb |
| Owner (Regel 5) | Systeminventar | Owner-String ungeprüft | halb |
| Zustandsmaschine (Regel 6) | Katalog + 50 Zeilen | Verzeichnis existiert nicht | leer |
| Simulation ist Wahrheit (7) | Tests | teilweise über C-Tests | halb |
| Kein Fertig ohne Beleg (8) | Bild aus der Engine | kein Gate ruft Belege | nur Prosa |
| Kleine Pakete (9) | Task mit Abnahmekriterium | keine Prüfung | nur Prosa |
| Geschlossen bleibt geschlossen (10) | Statusvokabular | Registerprüfung | mechanisch |
| Doc-IDs (11) | neue Kommentare | nur vorhandene IDs geprüft | halb |
| Kontext-Kompression (12) | Datei je Kompression | Ordner fehlt | nur Prosa |
| Stilvertrag | `style_check.py` vor Commit | nirgends aufgerufen | nur Prosa |
| WARN ist BLOCK | Freigabe mit Owner, Ablauf | kein Produzent für WARN | Theater |

## Einzelbefunde

### P0 — Regel ohne Durchsetzung, mechanisch machbar

**F-01 Identität und Commit-Body.** Nirgends im Baum prüft etwas Autor,
Committer oder Body. Es gibt keinen `commit-msg`-Hook; die vier vorhandenen
Hooks prüfen nur den Checkpoint. Auf diesem Klon ist `core.hooksPath` nicht
gesetzt, also läuft **gar kein** Hook. Die P0-Regel ist zu 100 Prozent
Erwartung an Wohlverhalten. Durchsetzung: `commit-msg`-Hook, der Autor und
Committer gegen die eine erlaubte Identität prüft, einen nichtleeren Body
verlangt und die verbotenen Zeilen ablehnt; derselbe Vergleich zusätzlich in
Preflight gegen den letzten Commit. Aufwand: eine Stunde, nicht ein Konzept.

**F-02 Stilvertrag.** `style_check.py` wird von genau zwei Dateien erwähnt:
von sich selbst und von `docs/00-governance/style-contract.md`. Preflight ruft
ihn nicht, die CI ruft ihn nicht, kein Hook ruft ihn. Der Vertrag sagt „vor
jedem Commit“, die Mechanik sagt „wenn jemand daran denkt“. Dazu ist das
Skript selbst löchriger als sein Vertrag:

- Die Wortlisten sind bereits auseinandergelaufen: der Vertrag verbietet
  `Pixel`, das Skript kennt das Wort nicht.
- `check_strings` und `check_preview_files` führen **getrennte**
  `seen_texts`-Wörterbücher. Ein Text, der in `content/strings.json` und in
  `preview/` identisch steht, passiert die Dublettenprüfung. Genau die
  Dublette, die der Vertrag meint, ist ungeprüft.
- Das Skript gibt „keine Widersprüche“ aus, prüft aber keinen einzigen
  Widerspruch. Es meldet außerdem „Spieltexte in preview/ geprüft“, auch wenn
  das Verzeichnis fehlt.
- `content/strings.json` fehlt in der Pflichtliste von
  `check_content_contracts`. Fehlt die Datei, blockt nur das unaufgerufene
  Stilskript, nicht Preflight.

Durchsetzung: Stilprüfung als Preflight-Stufe, ein gemeinsames Wörterbuch,
ein gemeinsames `seen_texts` über beide Quellen, und die Ausgabe darf nur
sagen, was der Code wirklich geprüft hat.

**F-03 Pipeline-Pflicht und `Last run`.** Kein Gate liest die Läufe. Preflight
kennt `Last run` nicht, der Commit-Hook kennt nur die drei Marker, die CI
kennt nur Build und SSOT. Damit ist die P0-Pipeline eine Zeremonie: ein Lauf
kann fehlen, fehlschlagen oder ohne Distill enden, und der Commit geht durch.
Durchsetzung: Preflight vergleicht die `Last run`-ID in `AGENTS.md` mit dem
neuesten Run-Ordner und dessen Manifest-Zustand (`success`,
`completed_with_errors`, `checkpoint`); ein offener Checkpoint blockt. Das ist
deterministisch, braucht kein Modell und wirkt auch ohne Werkbank.

**F-04 Die Werkbank liegt außerhalb jeder Prüfung.** `.agents_factory` steht
in `exclude_directories`. Damit sind Rollen, Verträge, Guard, Scheduler und
alle `.mjs`-Dateien von LOC, Markern, JSON- und Syntaxprüfung ausgenommen. Die
Prüfstrategie der Werkbank (`node --check`, Guard-Matrix, Contract-Parser)
steht in `README.txt` als Handarbeit. Ein kaputtes `contracts/output.json`
fällt erst auf, wenn ein bezahlter Modelljob läuft. Durchsetzung: eine
Preflight-Stufe „Werkbank“ mit `JSON.parse` über alle Vertrags- und
Jobdateien und `node --check` über `ci/*.mjs`; keine LOC-Grenze, keine
Kategorie, nur Syntax und Vertrag.

**F-05 Prozessgrenze.** `guard.mjs` wird von `run.mjs` und `llm.mjs` benutzt,
also nur innerhalb der Werkbank. Die Regel behauptet „technisch und
unabhängig vom Prompt“. Für jeden Agenten, der nicht durch `run.mjs` läuft —
inklusive der Subagenten der Host-Umgebung — ist sie unwahr: dort gibt es
keinen Guard, sondern eine Shell. Zusätzlich widerspricht sich das Regelwerk
selbst: Regel 2 verbietet Preflight im Subagenten, aber
`.agents_factory/roles/preflight.txt` und `jobs/preflight.json` existieren
weiter und weisen eine Rolle genau dazu an. Das ist keine Lücke, das ist ein
Widerspruch mit Aktenzeichen. Durchsetzung: Rolle entfernen oder Regel 2
ehrlich auf „Werkbank-Rollen“ begrenzen.

**F-06 Kein Timeout — außer im Preflight.** P0 sagt: keine künstlichen
Fristen, Kommandos enden durch ihren Exit. `preflight_build.py` setzt
`timeout=120` für den Build und zweimal `timeout=60`; der Actions-Workflow
setzt `timeout-minutes: 30`. Entweder ist der Satz zu absolut formuliert oder
der Preflight bricht ihn. Beides zugleich ist ein Regelwerk, das sich selbst
nicht liest.

**F-07 Belegpflicht.** Preflight ruft Build, Parität, Goldwerte und SSOT.
`verify_m1.py` bis `verify_m34_visible.py`, `verify_roof_lod.py`,
`verify_save_store.py` und `verify_ux.py` ruft niemand. Regel 8 verlangt für
visuelle Änderungen ein Bild aus der Engine; es gibt keinen Auslöser, der
einen geänderten Host-Pfad mit dem passenden Verifier verbindet. Die Belege
sind gut, ihre Verdrahtung fehlt.

**F-08 Zahlen im Code.** `AGENTS.md` und die Guardrails sagen: Zahlen stehen
in `content/`. Der Inhaltsvertrag hält trotzdem `23` Ressourcen, `11`
Site-Typen und `32` Instanzen als Literale in Python — zusätzlich zu den
C-Enums `SIMCORE_RES_COUNT`, `SIMCORE_SITE_TYPE_COUNT` und
`SIMCORE_MAX_SITES` und zusätzlich zu den JSON-Dateien. Drei Quellen für eine
Kapazität, keine davon abgeleitet. Das ist genau die Doppelwahrheit, die der
Rest des Repos verbietet.

**F-09 CI.** `.circleci/config.yml` liegt nicht im Baum; der erklärte Gate
ist ein externer Status-Kontext, den niemand aus dem Repository reproduzieren
kann. Der versionierte Actions-Workflow ruft `circleci testsuite run` aus
GitHub Actions heraus — eine Verbindung, die ohne Projekt-Token nicht trägt —
und gilt laut `ci-gates.md` ausdrücklich nicht als Gate. Unterm Strich: es
gibt keinen versionierten, vollständigen Prüflauf, der Preflight enthält.
Entweder wird die Pipeline versioniert oder der Verzicht wird ehrlich als
lokale Pflicht bezeichnet, ohne das Wort Gate.

### P1 — Durchsetzung vorhanden, aber umgehbar

**F-10 Preflight-Einstieg.** Regel 2 nennt `scripts/preflight.ps1`. Auf Linux
und in jeder CI ohne `pwsh` existiert dieser Einstieg nicht; `CLAUDE.md`
weicht auf Python aus, der Rollenprompt zementiert PowerShell samt
`tools/w64devkit`-Pfad. Zwei Einstiege, zwei Plattformen, eine Regel. Der
Python-Aufruf ist der kanonische; der Wrapper sollte als optional markiert
werden, nicht als Vorschrift.

**F-11 Doc-IDs.** Der Vertrag sagt, die Registry stehe in `docs/INDEX.md`; sie
steht in `docs/00-governance/doc-id-contract.md`, und der Index verlinkt nur.
Geprüft werden ausschließlich Zeilen, die bereits eine ID enthalten — die
Regel „neue oder geänderte Erklärkommentare nennen genau eine ID“ ist damit
strukturell unprüfbar. 20 IDs decken einen Baum mit über 100 Dokumenten; die
Governance-Dokumente selbst tragen keine. Durchsetzung wäre möglich: im
Git-Diff neue Kommentarzeilen finden und ohne gültige ID blocken.

**F-12 Owner.** Der Owner einer Hotzone-Kategorie ist ein freier String, der
nur auf „nicht leer“ geprüft wird. Das Systeminventar kennt 16 Owner, die
Konfiguration nutzt zwei. Ein Tippfehler im Owner blockt nichts. Der Vertrag
„jedes System hat einen Owner“ ist damit eine Etikette, keine Prüfung.

**F-13 Zustandsmaschinen.** Regel 6 und der Katalog beschreiben Maschinen mit
50-Zeilen-Deckel. `simcore/src/machines` existiert nicht; die Kategorie hat
null Dateien und die Grenze 0. Der Deckel schmückt also eine Schublade, die
es nicht gibt, und wäre bei der ersten echten Datei nicht kalibriert. Dazu
prüft niemand, ob der Katalog zu den Definitionen passt. Entweder die
Kategorie ruht, bis der Code da ist, oder es braucht eine Prüfung
Katalog gegen Definition.

**F-14 WARN ohne Produzenten.** `accepted-warnings.json` ist leer, und
`preflight.py` erzeugt genau eine Warnung: den Bootstrap ohne Git. Damit ist
`WARN_ACCEPTED` im Normalbetrieb unerreichbar. Drei Dokumente erklären
ausführlich ein Verfahren, das nie feuert, während die echten Hinweise
(Hotzone-Notizen) bewusst keine Warnungen sind. Entweder das Verfahren
bekommt echte Produzenten oder es verschwindet.

**F-15 Regel 12.** `.agents/kompression` existiert nicht. Die Ablage ist
gitignored, also von keinem Gate und keiner Historie prüfbar; die Regel hat
weder Owner noch Abnahmekriterium. Sie ist Erinnerung, kein Vertrag, und
sollte auch so heißen.

### P2 — Doku und Redundanz

**F-16 Doku-Drift.** `docs/00-governance/INDEX.md` lässt `style-contract.md`
weg, obwohl `docs/INDEX.md` ihn führt. Drei Ranglisten, zwei
Regel-Nummerierungen, ein fehlender Rang 3. Der Preflight prüft, dass jede
Datei unter `docs/` im Hauptindex steht, aber nicht, dass ein Unterindex
vollständig ist.

## Wo doppelt gedacht wird

| Gegenstand | Fassungen | Risiko |
|---|---|---|
| Rangordnung | `AGENTS.md`, `CLAUDE.md` | widersprüchlich, Rang 4 |
| Hotzone-Vertrag | `AGENTS.md`, `preflight-contract.md`, `CLAUDE.md`, `config/preflight.json` | vier Prosa-Fassungen, eine Mechanik |
| WARN-Semantik | `AGENTS.md`, `preflight-contract.md`, `accepted-warnings.json` | drei Erklärungen, kein Produzent |
| Stil-Wortliste | `style-contract.md`, `style_check.py` | bereits divergiert (`Pixel`) |
| Entscheidungsstatus | `decision-management.md`, `preflight_contracts.py` | zwei Listen, gleicher Inhalt |
| Kapazitäten | `content/*.json`, `simcore_types.h`, `preflight_contracts.py` | drei Quellen, keine Ableitung |

Das Gegenbeispiel steht direkt daneben: die Phasenreihenfolge existiert genau
einmal als Satz und wird genau einmal geprüft. So sieht eine Regel aus, die
funktioniert.

## Was fehlt an Verbindung

- `style_check.py` → Preflight oder Commit-Hook.
- `verify_m*`, Dach-LOD, SaveStore, UX → ein Gate, das geänderte Pfade auf
  Pflichtbelege abbildet.
- Identitätsregel → `commit-msg`.
- `contracts/output.json` → eine Prüfung außerhalb eines Modellaufrufs.
- Pipeline-Pflicht → ein Vergleich `Last run` gegen Manifest.
- Systeminventar → Owner-Feld der Hotzone.
- Zustandskatalog → Definitionen im Code.
- CircleCI-Definition → Repository.
- Unterindex → Vollständigkeitsprüfung.

## Reihenfolge der Umsetzung

1. `commit-msg`-Hook: Identität, Body, verbotene Zeilen. Billig, P0, sofort.
2. Preflight ruft `style_check.py` und prüft `Last run` gegen das Manifest.
3. Preflight-Stufe „Werkbank“: JSON und `node --check`, ohne LOC.
4. `verify_*`-Belege an geänderte Pfade binden (Host, Save, Dach).
5. Owner gegen Systeminventar prüfen; Kapazitäten aus einer Quelle ableiten.
6. Ranglisten und Indizes auf eine Fassung zusammenziehen.

Punkte 1 bis 3 sind je unter einer Stunde Aufwand und schließen die drei
größten Löcher. Alles darüber ist Ordnung, nicht Sicherheit.

## Grenzen dieses Audits

Aussagen über den Modellbetrieb stammen aus `README.txt` und den dort
genannten Läufen, nicht aus einem eigenen Lauf. CircleCI wurde nicht
abgefragt; die Aussage zur fehlenden Konfiguration stammt aus dem Baum und aus
`ci-gates.md`. Es wurde kein Windows- und kein `pwsh`-Lauf gemacht. Preflight
lief einmal vollständig (Build, C-Tests, SSOT, Parität, Goldwerte) mit `PASS`.
