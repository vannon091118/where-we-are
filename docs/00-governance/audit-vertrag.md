# Auditvertrag: 10 Kategorien, feste Schwellen

Jede Phase endet mit einem Auditbericht unter `audit/<phase>.md`. Der Bericht
wird nicht „nach Gefuehl“ abgenommen: `scripts/audit_pruefen.py` prueft ihn bei
jedem Preflight, `make audit` ist derselbe Lauf von Hand, und
`python3 scripts/audit_pruefen.py --abnahme pr` bzw. `--abnahme merge`
erzwingt die Schwelle mit Exit 1. Die Vorlage steht in `audit/VORLAGE.md` und
traegt die Kennzeichnung `<!-- vorlage -->`; nur so gekennzeichnete Dateien
sind von der Pruefung ausgenommen.

Ein Audit ist kein Stimmungsbild. Es nennt den Auftrag, das Ergebnis des
letzten Audits, zehn Noten mit Begruendung, die Gesamtnote und ausschliesslich
umsetzbare Auftraege. Ein Bericht ohne diese Teile blockt den Preflight.

## Aufbau

1. `## User Aufgabe` — Zeile `Stand: <sha>` des geprueften Commits, dann
   Auftrag in wenigen Saetzen, ohne Selbstlob. Der Stand muss ein Vorfahr von
   `HEAD` sein, sonst blockt der Preflight.
2. `## Ergebnis letztes Audit` — `Letztes Audit: audit/<datei>.md`, die Zeile
   `Offene Punkte: <n>` und je Auftrag aus diesem Bericht eine Zeile mit
   `erledigt` (mit Beleg) oder `offen` (mit Grund). Die Zahl muss zu den
   `offen`-Zeilen passen; der Validator zaehlt nach. Ein offener Punkt
   blockiert PR und Merge unabhaengig von der Note.
3. `## Audit` — Tabelle mit genau diesen zehn Kategorien, Note als Zahl mit
   zwei Nachkommastellen (0.00–10.00) und einer Begruendung. Jede Zeile nennt
   mindestens ein Kommando in Backticks und `Exit <n>`; eine Zeile ohne Beleg
   blockt, auch mit 10.00.
4. `## Gesamtbewertung` — `Gesamt: X.XX / 10.00`, arithmetisches Mittel der
   zehn Kategorien. Eine abweichende Summe blockt.
5. `## Umsetzungsauftraege` — nummerierte Auftraege `A-NN`, jeder eine
   ausfuehrliche Umsetzung: was gebaut oder korrigiert wird, wo (Pfad/Datei),
   wie (Schritte oder Verhalten) und womit es belegt wird (Kommando mit
   Exit). Ein Stichwort ohne Pfad und ohne Beleg ist kein Auftrag; neue Doku
   ist kein Auftrag. Bei einer Gesamtnote unter 10.00 mindestens einer; bei
   10.00 darf der Bericht die Abnahme ohne Auftrag aussprechen.

Die Detailpflicht gilt fuer Berichte mit einem `Stand:` nach `4170744` (dem
letzten Phasenstand vor dieser Regel); die fuenf Berichte bis dahin bleiben
Bestand. `scripts/audit_bericht.py` prueft die Pflicht an neuen Berichten
mechanisch, nicht als Erinnerung.

## Die zehn Kategorien und ihre festen Kriterien

Die zehn Kategorien sind fest und decken den User-Scope und die Produktvision
ab; eine Aenderung ist Code und Doku im selben Commit.

| Kategorie | 10.00 bedeutet |
|---|---|
| Auftragstreue | Jede geforderte Sache ist umgesetzt, nichts Ungefragtes dazu, nichts Weggelassenes. |
| Produktvision | Die P0-Vision des Auftrags ist erfuellt; kein Kompromiss, der sie spaeter bricht. |
| Doku und Stand | Dokumente, Pfade, Indexe und Aussagen stimmen mit dem Baum und dem letzten Lauf ueberein. |
| Korrektheit | Jeder gemeldete Defekt ist reproduziert, behoben und mit einem ausgefuehrten Beleg widerlegt. |
| Mechanische Erzwingung | Die Regel sitzt in Skript, Hook oder Gate; keine optionale Konvention, kein Erinnerungssatz. |
| Kein Parallelsystem | Eine Quelle der Wahrheit; keine zweite Ablage, kein zweiter Lauf, keine Schattenkopie. |
| Belege | Jede Behauptung hat Kommando, Exit und Kernzeile; nicht Ausgefuehrtes ist als solches benannt. |
| Sicherheit und Identitaet | Nur die Inhaber-Identitaet, keine Fremdzeichen im Body, keine Geheimnisse im Baum. |
| Wartbarkeit | Klarer Eigentuemer je Format und Pfad, keine Duplikate, keine Sonderfaelle ohne Test. |
| Lieferfaehigkeit | Lokales Gate gruen, Baum sauber, Push vorhanden, PR-Body nennt Stand und offene Punkte. |

## Schwellen

Der Validator rechnet, nicht der Auditor. Die offenen Punkte aus dem letzten
Audit zaehlen unabhaengig von der Note: Der Validator zaehlt sie in
`Ergebnis letztes Audit` und blockt PR und Merge, solange einer offen ist.

- **PR-Freigabe:** Gesamt ≥ 8.00, keine Kategorie < 7.00, kein offener Punkt
  aus dem letzten Audit.
- **Merge-Freigabe:** Gesamt ≥ 8.00, keine Kategorie < 7.00, kein offener
  Punkt aus dem letzten Audit.

Beide Schwellen stehen als Konstanten in `scripts/audit_bericht.py`; wer sie
aendert, aendert Code und Doku im selben Commit. `--abnahme pr` und
`--abnahme merge` liefern Exit 1 unter der Schwelle, ohne dass jemand die
Zahlen nachrechnen muss. Ein Merge unter der Schwelle ist kein
Ermessensfall, sondern ein Verstoss.

## Inhaber-Ausnahme fuer umgebungsbedingt offene Punkte

Ein Punkt, dessen Voraussetzung ausserhalb des Repos liegt (heute: ein echter
Modellaufruf, der `AGENT_KEYS` braucht), bleibt `offen` — er wird nie zu
`erledigt` umgelogen. Damit so ein Punkt einen abgegrenzten Merge nicht
dauerhaft blockt, gibt es genau eine mechanische Ausnahme:
`config/audit-ausnahmen.json`. Der Validator
(`scripts/audit_abnahme.py`, `lade_ausnahmen`) akzeptiert sie nur, wenn

- `von` exakt `VANNON091118` ist (die Inhaber-Identitaet aus `AGENTS.md`),
- `am` ein Datum `JJJJ-MM-TT` traegt,
- jeder genannte Punkt im Vorgaengerbericht wirklich `offen` ist,
- jeder Punkt einen Grund mit mindestens 20 Zeichen hat und
- hoechstens fuenf Punkte gelistet sind.

Jede verletzte Bedingung ist ein BLOCK, keine Warnung: eine Ausnahme fuer einen
Punkt, der gar nicht offen ist, ist ein Zahlendreher oder ein Betrugsversuch.
Die Ausnahme senkt **keine** Note; sie zaehlt nur den genannten Punkt nicht
gegen die Freigabe und wird bei jeder Abnahme namentlich gedruckt
(`offene Vorgaengerpunkte 2 (Ausnahme: A-53, A-54); PR frei`). Der Bericht
fuehrt die Punkte weiter als `offen`, die Zeile `Offene Punkte: <n>` bleibt
die volle Zahl.

## Merge nur ueber das Skript

GitHub Actions und CircleCI sind kein Gate; es gibt keinen zweiten Lauf im
Netz. Der Merge nach `main` laeuft ausschliesslich ueber
`scripts/abnahme_merge.sh`: Es fuehrt `python3 scripts/preflight.py` und
`python3 scripts/audit_pruefen.py --abnahme merge` aus, bricht bei Exit 1 ab
und merged erst danach `--ff-only`; anschliessend prueft es das Gate auf
`main` erneut, verlangt `main`-HEAD gleich dem geprueften Commit und laesst
`--abnahme merge` noch einmal laufen. Ein Merge von Hand ist ein Verstoss
gegen diesen Vertrag.

`--abnahme` akzeptiert nur einen Bericht, dessen `Stand:` der aktuelle Stand
ist oder seit dem nur `audit/`, Belege und der Stempel geaendert wurden. Ein
10.00-Bericht fuer alten Code ist damit wertlos; ein Bericht ausser dem
aeltesten muss seinen Vorgaenger nennen (Kette).

## Belege werden ausgefuehrt, nicht geglaubt

Jede Zeile in `audit/belege/<phase>.txt` (`- <kommando> => Exit <n>`) wird bei
`--abnahme` tatsaechlich gestartet und ihr Exit mit dem behaupteten Wert
verglichen. Die Whitelist steht als Argumentvektor in
`scripts/audit_abnahme.py` (`WHITELIST_ARGV`): Preflight, `make audit`, beide
Selbsttests, `bash -n scripts/abnahme_merge.sh` sowie lesende `git ls-files`,
`git show`, `git rev-parse`, `git status`, `git log`, `grep`, `rg` und
`git config --get/--get-regexp/--list`. Alles andere, Shell-Metazeichen,
fehlende Exit-Angaben und mehr als 40 Zeilen blocken benannt. Ausgefuehrt wird
ohne Shell (`subprocess.run(argv)`), damit ein Bericht keine zweiten Kommandos
anhängen kann.

## Akzeptierte Grenze: kein Server-Gate

Der Nutzer hat GitHub Actions, CircleCI, GitLab CI und jede andere
Server-Pipeline ausdruecklich ausgeschlossen (Entscheidung vom 03.12.2026).
Damit ist eine Grenze akzeptiert, nicht offen:

- Ein Push oder Merge am Abnahmeskript vorbei ist lokal nicht verhinderbar.
  Der Vertrag nennt das einen Verstoss; er tut nicht so, als koenne ein Skript
  einen entfernten Server zwingen.
- Ein Auditbericht fuehrt diesen Punkt deshalb nicht als Finding (kein A-NN)
  und nicht als Abnahmeblocker. Er darf nur als bewusste Grenze mit Beleg
  auftauchen; ein Bericht, der ihn als Auftrag fordert, ist falsch.
- Mechanisch geprueft wird das, was lokal pruefbar ist: `kein_ci()` in
  `scripts/audit_bericht.py` liest `git ls-files` und blockt Preflight wie
  Abnahme, sobald eine Workflow- oder Pipeline-Datei getrackt ist. Beleg:
  `python3 -c "from audit_bericht import kein_ci; from pathlib import Path;
  print(kein_ci(Path('.')))"` liefert `[]`.
- Wird CI doch wieder eingefuehrt, ist das eine neue Entscheidung mit neuem
  Befund; sie wird nie Gate, weil nur der lokale Pre-Commit im selben Baum mit
  demselben Beleg laeuft.

## Ablauf je Phase

1. Umsetzung und lokales Gate (`python3 scripts/preflight.py`) sind fertig.
2. Der Audit wird als eigener Subagent gefahren (spawn, nicht Selbstpruefung),
   mit dem Auftrag, die zehn Kategorien zu bewerten, offene Punkte zu pruefen
   und den Bericht mit ausfuehrlichen Auftraegen im vorgegebenen Aufbau zu
   liefern.
3. Der Main-Agent legt den Bericht als `audit/<phase>.md` ab; der Validator
   prueft Format, Mittel, offene Punkte und Abgleich mit dem letzten Audit.
4. Unter der PR-Schwelle bleibt der PR offen; die Auftraege gehen in die
   naechste Phase und stehen dort unter `Ergebnis letztes Audit`.
5. Vor Push und Merge: `python3 scripts/audit_pruefen.py --abnahme pr` bzw.
   `--abnahme merge` muss Exit 0 liefern; erst dann wird gemergt, danach wird
   auf `main` dasselbe lokale Gate erneut gefahren.

Eine Ausnahme in `config/audit-ausnahmen.json` traegt je Punkt `grund` und ein
Ablaufdatum `bis` (JJJJ-MM-TT); fehlt das Datum oder ist es vorbei, blockt die
Abnahme mit `BLOCK`. Eine Ausnahme ist damit immer befristet und wird nicht zur
Gewohnheit.
