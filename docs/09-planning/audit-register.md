# Audit-Register

Jeder offene Punkt dieses Vorhabens steht hier mit stabiler Kennung, Beleg,
Die fünf Pflichtfelder jeder Ausnahme (Prüfumfang, Ersatzbeleg, Ablauf, Widerruf, drei unabhängige Gründe) stehen in [ausnahmen](ausnahmen.md); `style_check` und `preflight` validieren sie bei jedem Lauf.

Eigentümer und Frist. `offen` heißt unerledigt, `Ausnahme AUS-<nr>` heißt formal gedeckt und
befristet geduldet, `erledigt` heißt mit Lauf belegt. Eine Frist ist das Datum,
nach dem ein Punkt wieder blockiert.

## Namenskonvention und Marker-Grenze

Die Kennungen lauten `AUDIT_XXX_<nummer>`, fortlaufend ab 001. Der Unterstrich
ist Absicht: der Preflight sucht Arbeitsmarker mit einem Ausdruck, der das
Markerwort als ganzes Wort verlangt (`scripts/preflight.py:57`):

```text
(?i)(?<!\w)(?:…)(?!\w)
```

Die Alternativen stehen in `config/preflight.json:181` unter `wip_markers`. Der
Unterstrich ist ein Wortzeichen (`\w`), also fehlt links die Wortgrenze und
`AUDIT_XXX_001` trifft nicht. Dieselbe Kennung mit Bindestrichen würde treffen,
weil der Bindestrich kein Wortzeichen ist. Deshalb steht hier kein Bindestrich
und das Markerwort nirgends als freies Wort. Aus demselben Grund heißt die
Arbeitsliste „To-do“.

## Befunde

| Kennung | Befund und Beleg | Eigentümer | Frist | Status |
|---|---|---|---|---|
| AUDIT_XXX_001 | Stilprüfung nicht durchgesetzt. Behoben: `scripts/preflight.py` ruft `sprach_pruefung.pruefe(contents)` auf; der Bericht hat den Abschnitt `## Sprachbefunde`. | Kernel | — | erledigt |
| AUDIT_XXX_002 | PASS behauptete Widerspruchsfreiheit ohne Prüfung. Behoben: Satzmuster, Register, Platzhalter, Matrix und Inventar werden geprüft; ein Lauf mit 0 Blockaden ist die einzige PASS-Quelle. | Kernel | — | erledigt |
| AUDIT_XXX_003 | String-Matrix unvollständig (11 gegen 34). Behoben: 34 Zeilen, mengengleich, sechs Spalten zeichengleich geprüft. | Kernel | — | erledigt |
| AUDIT_XXX_004 | Vier Platzhalter ohne Typ. Behoben: `day`, `level`, `count`, `zoom` typisiert; Semantik in der Config. Rest siehe AUDIT_XXX_013. | Kernel | — | erledigt |
| AUDIT_XXX_005 | HUD zeichnet Prozesssprache. Beleg: `host/world_hud.c:39`, `:43`. Katalog: 9 fremde Literale, 1 Prozesswörter. | Presentation | 2027-03-31 | Ausnahme AUS-005 |
| AUDIT_XXX_006 | Live-Rückmeldung nennt Kern und Stätte, ASCII-Umlaute. Beleg: `host/live_actions.c:156`, `:162`; `host/live_panels.c`. Katalog: 12 fremde Literale, 4 Prozesswörter. | Presentation | 2027-03-31 | Ausnahme AUS-006 |
| AUDIT_XXX_007 | Vorschau zeigt Spieltexte außerhalb der Quelle. Beleg: `preview/game.js:103`, `:156`, `:542`; `preview/lib/peace-ui.js:23`. Katalog: 211 fremde Literale, 15 Prozesswörter, 62 Dubletten je Datei; die 29 dateiübergreifenden führt AUDIT_XXX_031. | Presentation | 2027-03-31 | Ausnahme AUS-007 |
| AUDIT_XXX_008 | Dubletten und ASCII-Umlaute im C-Baum. Beleg: `host/actions.c:81`, `host/ui.c:121`, `host/save_store.c`. Katalog: 69 fremde Literale, 8 Prozesswörter, 5 Dubletten. | Presentation | 2027-03-31 | Ausnahme AUS-008 |
| AUDIT_XXX_009 | Wortverbotsliste erreichte nur zwei Quellen. Behoben: Registerliste in der Config, 72 Wörter mit Flexionsendungen, Prüfung über C-Senken und JavaScript-Textsenken. | Kernel | — | erledigt |
| AUDIT_XXX_010 | Dublettenregel unscharf. Behoben: Regel 2 trennt Quelle und Zitat; die Matrix prüft die Quelle, die Doku darf zitieren. | Kernel | — | erledigt |
| AUDIT_XXX_011 | Render-Beleg nicht reproduzierbar. Der `contentDigest` ist inhaltsabgeleitet und mit `make parity` und `make golden` neu gebunden (`75a37ed4…`, Mutationsprobe belegt). AUS-011 deckt die zwei Render-Blockaden; Widerruf bei Toolchain im PATH oder frischem Belegdigest. Referenz: `docs/09-planning/bilder/render-evidence.json`. | Kernel | 2027-03-31 | Ausnahme AUS-011 |
| AUDIT_XXX_012 | Graphify und Memory fehlen: kein Connector, kein Index, kein Token. Formale Ausnahme; Ersatz ist der Doc-ID- und Pfadcheck im Preflight. Quelle: `docs/12-projekt/technik.md:109`. | Kernel | 2027-03-31 | Ausnahme AUS-012 |
| AUDIT_XXX_013 | Flexionsdaten der Platzhalter waren Platzhalter. Entschieden: fünf NP und ein WORT mit Numerus, Genus, Kasus; ZAHL braucht kein Genus, weil Zahlen nicht flektieren. Die Prüfung verlangt die drei Felder nur noch für NP und WORT und meldet `unbekannt` nur dort. | Kernel | — | erledigt |
| AUDIT_XXX_014 | Inventar deckte die lebenden Flächen nicht: `preview/game.js` und neun Host-Dateien mit Textsenken fehlten. Behoben: 32 Dateien, 425 Befunde; `preview/game.js` allein trägt 60 fremde Texte. | Kernel | — | erledigt |
| AUDIT_XXX_015 | Dubletten wurden nur je Datei erkannt. Behoben: die globale Zählung `inventar.dublette:*` führt identische Texte über alle Dateien zusammen (29 Texte, AUDIT_XXX_031). | Kernel | — | erledigt |
| AUDIT_XXX_016 | Scannerblindheiten bleiben teilweise: HTML-Attribute außerhalb der Textsenken und `host/ui_dump.c`, `host/m32_io.c`, `host/save_check.c` (Prozessausgabe) liegen außen vor. Mehrzeilige Aufrufe sind seit AUDIT_XXX_030 erfasst; die Zähler sind weiter eine Untergrenze. | Kernel | 2027-06-30 | offen |
| AUDIT_XXX_017 | Übersetzbarkeit mechanisch belegt: `scripts/sprach_locale.py` leitet aus der deutschen Config eine synthetische Locale ab (Register und Lexikon verfremdet, Muster unverändert); jedes Selbsttest-Urteil bleibt gleich. Das ist ein Mechanik-Beleg, keine Sprache. Eine echte Zielsprache bleibt Inhalt. | Kernel | — | erledigt |
| AUDIT_XXX_018 | Wirkungslose Config-Schlüssel (`wortstellung`, `satzzeichen`) behaupteten eine Prüfung, die niemand las. Behoben: entfernt; der Vertrag beschreibt nur noch, was der Motor tut. | Kernel | — | erledigt |
| AUDIT_XXX_019 | Die Prozesswortliste ist endlich und die Großschreibung unbekannter Wörter gilt als Nomen. `Ticks` und `Kerne` blockieren jetzt, ein erfundenes `Qwertzuiop` passiert als Nomen. Semantische Trennung ist damit belegt, nicht garantiert. Quelle: `scripts/sprach_lexik.py:55`. | Kernel | 2027-06-30 | offen |
| AUDIT_XXX_020 | Mock deckte nur den kanonischen Vektor. Behoben: `scripts/js_kette/vektoren.json` hält je Vertragsform einen echten Kernlauf; die Abdeckung wird aus `command-arity.json` abgeleitet, eine fehlende Form ist ein Fehlschlag, ein Vektor ohne Vertragsform ebenfalls. Der Mock schätzt nicht, er wirft. | Kernel | — | erledigt |
| AUDIT_XXX_021 | HTTP- und Persistenzpfad headless ausgeführt: `http_probe.py` startet den echten Handler, prüft 200 mit Hash, 400 bei falscher Argumentzahl und 200 bei leerem Strom; der Speicher liegt als Datei auf Platte und wird zurückgelesen. DOM-Rendering und IndexedDB bleiben offen (AUDIT_XXX_033). | Kernel | — | erledigt |
| AUDIT_XXX_022 | Negative und Null-Ticks wurden angenommen. Behoben: `[0-9\s]+` in Client und Server, dazu `1 <= tick <= 2000` im gemeinsamen Vertrag. | Kernel | — | erledigt |
| AUDIT_XXX_023 | Clientfilter kannte `buildsite` nicht, der Server schon; ein gebautes Bauwerk fiel beim Laden aus dem Befehlsstrom. Behoben in `preview/lib/commands.js`, Test hält den Fall. | Kernel | — | erledigt |
| AUDIT_XXX_024 | Prozesssprache umging die Wortliste über Komposita: `Tickzahl`, `Kernhaus`, `Simulationsschritt` passierten. Behoben: Komposita-Köpfe ab vier Zeichen; der Selbsttest hält die Fälle. | Kernel | — | erledigt |
| AUDIT_XXX_025 | Spielstand-Import ohne Grenzen: 100000 Befehle, `NaN` als Tick, Slot 999 und 2-MB-Hashes wurden angenommen. Behoben: 300 Befehle (config/command-arity.json), endliche Zahlen, Slot 1 bis 3, 128 Zeichen Hash, 1 MB Datei. | Kernel | — | erledigt |
| AUDIT_XXX_026 | Der Unterstrich umging die Prozesswortliste: `Tick_Zahl` traf kein Registerwort. Behoben: der Komposita-Zweig erkennt `_` als Fortsetzung. | Kernel | — | erledigt |
| AUDIT_XXX_027 | Die Kompositaregel blockte legitimes `Kernobst`. Behoben: Ausnahmeliste in der Config, Selbsttest hält den Positivfall. | Kernel | — | erledigt |
| AUDIT_XXX_028 | Fehlende Argumentprüfung: `tick 2 3` wurde stillschweigend als `tick 2` gelesen. Behoben: `config/command-arity.json` mit Argumentzahl je Befehl; Client und Server lesen sie. | Kernel | — | erledigt |
| AUDIT_XXX_029 | Der Filtervergleich hing am Import des ganzen Servergraphen. Behoben: `preview/command_contract.py` liest nur den Vertrag; der Test vergleicht beide Umsetzungen gegen die Datei. | Kernel | — | erledigt |
| AUDIT_XXX_030 | Der Scanner war zeilenweise und übersah mehrzeilige Senken (C-Aufrufe über Zeilen, JS-Templates). Behoben: Aussagen werden bis zur Klammer- beziehungsweise Backtick-Balance zusammengezogen; zusätzliche Literale stehen im Katalog. | Kernel | — | erledigt |
| AUDIT_XXX_031 | Dubletten wurden nur je Datei gezählt, nicht über Dateien hinweg. Erkennung behoben: eine globale Zählung als eigener Befund `inventar.dublette:*` mit 29 Texten; die Dubletten selbst bleiben geduldet. Quelle: `scripts/sprach_inventar.py:100`. | Presentation | 2027-03-31 | Ausnahme AUS-031 |
| AUDIT_XXX_032 | Mehrzeiler wurden gefunden, aber verworfen. Behoben: `_normal` faltet Zeilenumbrüche, der Vergleich läuft gegen die Quelle. Beleg: eingebaute Abweichung `Tag\n{day}!` erzeugte `Neuer Sprachbefund … (1)` und Exit 1; nach Rücknahme Exit 0. Der Selbsttest prüft beide Fälle bei jedem Lauf. | Kernel | — | erledigt |
| AUDIT_XXX_033 | DOM-Rendering und IndexedDB sind nicht ausführbar: Node hat keine DOM-Runtime, kein Browser im Baum, ein Shim prüfte nur sich selbst. Formale Ausnahme; Ersatz ist der headless HTTP- und Speicherpfad. Quelle: `scripts/js_kette/dom.mjs:35`. | Kernel | 2027-03-31 | Ausnahme AUS-033 |
| AUDIT_XXX_034 | Die frueher hier genannte Datei scripts/preflight_ausnahmen.py ist am 2026-12-04 ersatzlos entfallen; ihre Widerrufspruefung (AUS-011) prueft die Toolchain im PATH und den Render-Beleg (contentDigest-Vergleich). Der Beleg bleibt alt (4a1b...), deshalb deckt AUS-011 die zwei Render-Blockaden; eine frische Bindung macht die Ausnahme selbst unnoetig. | Kernel | 2027-03-31 | erledigt |
| AUDIT_XXX_035 | LOC-Ausnahme host/world_view.c: 367 Code-Zeilen, 15 Kommentarzeilen, bis 2027-03-31; Audit statt anonymer Grenze. Beleg: `config/preflight.json:128`. | Presentation | 2027-03-31 | Ausnahme AUS-035 |

## To-do

Jeder offene oder geduldete Punkt genau einmal, jeweils mit AUDIT-ID,
Eigentümer, Frist, Beleg und Status.
Ausnahmen stehen mit drei Gründen, Prüfumfang, Ersatzbeleg und maschinellem Widerruf in
[ausnahmen](ausnahmen.md).

- [ ] AUDIT_XXX_005 — HUD zeichnet Prozesssprache (Eigentümer: Presentation; Frist: 2027-03-31; Beleg: host/world_hud.c:39; Status: Ausnahme AUS-005)
- [ ] AUDIT_XXX_006 — Live-Rückmeldung nennt Kern und Stätte, ASCII-Umlaute (Eigentümer: Presentation; Frist: 2027-03-31; Beleg: host/live_actions.c:156; Status: Ausnahme AUS-006)
- [ ] AUDIT_XXX_007 — Vorschau zeigt Spieltexte außerhalb der Quelle (Eigentümer: Presentation; Frist: 2027-03-31; Beleg: preview/game.js:103; Status: Ausnahme AUS-007)
- [ ] AUDIT_XXX_008 — Dubletten und ASCII-Umlaute im C-Baum (Eigentümer: Presentation; Frist: 2027-03-31; Beleg: host/actions.c:81; Status: Ausnahme AUS-008)
- [ ] AUDIT_XXX_011 — Render-Beleg nicht reproduzierbar (Eigentümer: Kernel; Frist: 2027-03-31; Beleg: docs/09-planning/bilder/render-evidence.json:1; Status: Ausnahme AUS-011)
- [ ] AUDIT_XXX_012 — Graphify und Memory fehlen: kein Connector, kein Index, kein Token (Eigentümer: Kernel; Frist: 2027-03-31; Beleg: docs/12-projekt/technik.md:109; Status: Ausnahme AUS-012)
- [ ] AUDIT_XXX_016 — Scannerblindheiten bleiben teilweise: HTML-Attribute außerhalb der Textsenken und host/... (Eigentümer: Kernel; Frist: 2027-06-30; Beleg: host/ui_dump.c:1; Status: offen)
- [ ] AUDIT_XXX_019 — Die Prozesswortliste ist endlich und die Großschreibung unbekannter Wörter gilt als Nomen (Eigentümer: Kernel; Frist: 2027-06-30; Beleg: scripts/sprach_lexik.py:55; Status: offen)
- [ ] AUDIT_XXX_031 — Dubletten wurden nur je Datei gezählt, nicht über Dateien hinweg (Eigentümer: Presentation; Frist: 2027-03-31; Beleg: scripts/sprach_inventar.py:100; Status: Ausnahme AUS-031)
- [ ] AUDIT_XXX_033 — DOM-Rendering und IndexedDB sind nicht ausführbar: Node hat keine DOM-Runtime, kein Bro... (Eigentümer: Kernel; Frist: 2027-03-31; Beleg: scripts/js_kette/dom.mjs:35; Status: Ausnahme AUS-033)
- [ ] AUDIT_XXX_035 — LOC-Ausnahme host/world_view.c: 367 Code-Zeilen, 15 Kommentarzeilen, bis 2027-03-31; Au... (Eigentümer: Presentation; Frist: 2027-03-31; Beleg: config/preflight.json:128; Status: Ausnahme AUS-035)

## Entscheidungen

Die drei Entscheidungen wurden mit dem Auftrag „alles erarbeiten“ als erteilt
behandelt, nicht stillschweigend vorausgesetzt. Sie sind damit nicht mehr
blockierend.

| Kennung | Entscheidung | Gewählt | Status |
|---|---|---|---|
| E-01 | Ratschenmodus | Neue und veränderte Befunde blockieren, Altlasten befristet einfrieren | ENTSCHIEDEN |
| E-02 | Freigabe für `content/strings.json` und String-Matrix | Erteilt: nur Struktur und Typen, kein Spieltext umformuliert | ENTSCHIEDEN |
| E-03 | Ablaufdatum der eingefrorenen Befunde | 31.03.2027 | ENTSCHIEDEN |
