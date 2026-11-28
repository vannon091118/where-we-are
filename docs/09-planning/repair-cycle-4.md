# Reparaturzyklus 4

Ausgangslage: Der Kern kompiliert, aber 18 von 39 Tests waren rot, weil drei Commands stillgelegt wurden. Das Entscheidungsregister hatte zehn IDs verloren, zwei Verträge zeigten auf Pfade, die es nicht gibt, und mehrere Dokumente widersprachen den Daten. Gate 0 bleibt unbestanden; dieser Zyklus macht den Baum lauffähig und die Doku widerspruchsfrei, nicht spielbar.

Reihenfolge: erst das Fundament, dann die Governance, dann die Doku, zuletzt der Beleg. Jede Phase endet mit einem prüfbaren Ergebnis. Kein Commit ohne menschliche Freigabe (AGENTS.md Regel 3).

## Offene Designentscheidungen: Vier-Perspektiven-Audit

Drei Punkte lagen beim Zusammenführen von `main` als Widerspruch vor. Sie sind hier entschieden, jeweils gegen Skalierbarkeit, Wartbarkeit, Spielbarkeit und Vision geprüft.

### 1. Status von D-34 (Stack)

| Perspektive | Befund |
|---|---|
| Skalierbarkeit | Der Stack selbst begrenzt nichts; C11-Kern plus Defold-Host tragen 100.000 Entwurfskappe. |
| Wartbarkeit | Ein dauerhaft „vorgeschlagener" Stack ist kein Stack: niemand kann gegen ihn bauen. |
| Spielbarkeit | Ohne entschiedenen Stack gibt es keinen Build und damit kein Spiel. |
| Vision | Android und Browser gleichberechtigt, offline zuerst — Defold plus WebAssembly erfüllt das. |

**Entscheidung:** D-34 bleibt `ENTSCHIEDEN`. Die Abnahme ist davon getrennt und bleibt Gate 0. Entschieden heißt nicht bestätigt; README, Plattformarchitektur, Engine-Vertrag, Guardrails, Blueprint und Entscheidungsverwaltung sagen jetzt dasselbe.

**Nebenkorrektur:** D-34 nannte einen „C++-Simulationskern", der Code ist C11 mit C-ABI. Der Wortlaut ist auf den tatsächlichen Stand gezogen; C++ bleibt ausschließlich die Native-Extension-Brücke.

### 2. D-28 gegen D-35 (Kohorten)

| Perspektive | Befund |
|---|---|
| Skalierbarkeit | Kohorten sind der einzige Pfad zu 100.000 Menschen. Das Datenmodell muss ab Tag eins stehen, sonst wird Phase 2 ein Umbau. |
| Wartbarkeit | Zwei IDs mit demselben Thema sind zwei Wahrheiten; D-17 kann nur einen Nachfolger haben. |
| Spielbarkeit | 48 Individuen ohne Kohortenpfad machen die vertikale Scheibe früher prüfbar. |
| Vision | Die Vision verlangt Kohorten für die große Welt, nicht für die erste Scheibe. |

**Entscheidung:** D-28 bekommt sein ursprüngliches Thema „Menü" zurück, weil `string-matrix.md` darauf verweist und Regel 10 ID-Umdeutung verbietet. D-35 ist `ENTSCHIEDEN`: Modus `AGGREGATED` und Kohortenschlüssel existieren ab dem ersten Datenmodell, die Kohortenausführung kommt in Phase 2. D-17 wird durch D-35 ersetzt, nicht durch D-28.

### 3. D-29 (MVP-Akteur)

| Perspektive | Befund |
|---|---|
| Skalierbarkeit | Die Zahl 42 bleibt unverändert; nur der Akteur wird benannt. |
| Wartbarkeit | Eine Formulierung, die dem Pfeiler 6 widerspricht, erzeugt später zwei Prototypen. |
| Spielbarkeit | „Siedlung sichert 42 Nahrung pro Tag" ist headless messbar; „Spieler sammelt" ist es auch, aber es ist das falsche Spiel. |
| Vision | „Er führt nicht den Arm des Holzfällers." Der Spieler führt indirekt. |

**Entscheidung:** D-29 ist `PRAEZISIERT`: zehn Spieltage, 42 Nahrung pro Tag, Akteur ist die Siedlung, der Spieler führt über Prioritäten und Orte. Der Zwischeneintrag D-65 entfällt wieder — er hätte nur dieselbe Entscheidung ein zweites Mal geführt.

## R0 — Kern und Extension

| ID | Aufgabe | Abnahme |
|---|---|---|
| T-01 | Doppelten Quellbaum `cpp-core/src` und `cpp-core/include` entfernen | `cpp-core/` enthält nur Makefile und tests |
| T-02 | `CC ?= cc` statt hartem `clang` | Preflight baut ohne Spezialcompiler |
| T-03 | Extension auf Lua-5.1-API: `luaL_register`, `lua_newuserdata` mit zwei Argumenten, Metatabelle über `luaL_getmetatable`/`lua_setmetatable` | kein 5.2-Aufruf mehr |
| T-04 | `TRANSFER_LOT` funktionsfähig, atomar, erhaltend, überlaufsicher | Erhaltungs- und Atomaritätstests grün |
| T-05 | `CONSUME_LOT` funktionsfähig, ohne negativen Bestand | Konsumtest grün |
| T-06 | `ADD_LOT` und `SET_SEED` nur im Seeding-Fenster (`tick == 0`) | kein Güterzuwachs nach dem ersten Tick |
| T-07 | Voller Testlauf | 39 von 39, Exit 0 |

## R1 — Entscheidungsregister

| ID | Aufgabe | Abnahme |
|---|---|---|
| T-08 | Fehlende IDs D-18 bis D-27 ins Register übernehmen, D-36 bis D-64 unangetastet | 64 Zeilen, 64 JSON-Einträge |
| T-09 | D-28 auf Menü zurückführen, D-17 auf D-35 zeigen lassen | eine Wahrheit je Thema |
| T-10 | D-29 auf den Siedlungsakteur praezisieren | Vision und Abnahme stimmen überein |
| T-11 | D-35 entscheiden und `open-decisions.md` leeren, ohne Fragen zu verschieben | keine offene Designentscheidung mehr |
| T-12 | `content/decisions.json` und Register gleich halten | ID, Status und Thema identisch |
| T-13 | Preflight prüft ID, Status und Thema in beiden Dateien | neuer Check mit Selbsttest |

## R2 — Dokumente, die den Daten widersprachen

| ID | Aufgabe | Abnahme |
|---|---|---|
| T-14 | „10" aus `simulation-kernel.md` und `string-matrix.md` entfernen | nur 0, 1, 3 |
| T-15 | H1 in `online-services.md` zurück | Datei beginnt mit `#` |
| T-20 | D-34-Status in README, Plattformarchitektur, Engine-Vertrag, Guardrails, Blueprint und Entscheidungsverwaltung angleichen | nirgends mehr „Vorschlag" |

## R3 — Verträge und Prüfung ausführbar machen

| ID | Aufgabe | Abnahme |
|---|---|---|
| T-16 | `docs/handoff/claims.json` und `docs/handoff/mailbox/` anlegen | beide Pfade existieren |
| T-19 | Artefakt-Prüfung auf versionierte Dateien begrenzen | zwei Läufe hintereinander PASS |

## R4 — Beleg

| ID | Aufgabe | Abnahme |
|---|---|---|
| T-17 | Preflight zweimal hintereinander | beide Läufe PASS |
| T-18 | Kein Commit ohne Freigabe | `git status` zeigt nur gewollte Änderungen |

## Ergebnis

| ID | Ergebnis | Beleg |
|---|---|---|
| T-01 | erledigt | `cpp-core/` enthält nur Makefile und tests |
| T-02 | erledigt | Bau ohne clang |
| T-03 | erledigt | `g++ -Wall -Wextra -Werror` gegen Lua 5.1.5, Exit 0 |
| T-04 | erledigt | Erhaltungs- und Atomaritätstests grün |
| T-05 | erledigt | Konsumtest grün |
| T-06 | erledigt | seeding-only durchgesetzt |
| T-07 | erledigt | 39 von 39, Exit 0 |
| T-08 | erledigt | 64 Registerzeilen, 64 JSON-Einträge |
| T-09 | erledigt | D-28 Menü, D-17 auf D-35 |
| T-10 | erledigt | D-29 `PRAEZISIERT` |
| T-11 | erledigt | D-35 `ENTSCHIEDEN`, keine offene Designentscheidung |
| T-12 | erledigt | JSON und Markdown gleich |
| T-13 | erledigt | drei Fehlerfälle einzeln nachgewiesen |
| T-14 | erledigt | nur 0, 1, 3 |
| T-15 | erledigt | H1 zurück |
| T-16 | erledigt | `claims.json` und `mailbox/` existieren |
| T-19 | erledigt | Prüfung liest `git ls-files` |
| T-20 | erledigt | sechs Dokumente angeglichen |
| T-17 | erledigt | zwei Läufe PASS |
| T-18 | erledigt | kein Commit |

Offen bleibt allein die Abnahme, nicht die Entscheidung: Gate 0 braucht einen echten Defold-Build auf Android und HTML5 mit identischem Replay-Hash. Dafür fehlt in dieser Umgebung die Toolchain.

## Nicht in diesem Zyklus

| Punkt | Grund |
|---|---|
| `game.project` | Braucht den Defold-Editor; Handarbeit hat es bereits zweimal verschlimmert. |
| Gate 0, Android, HTML5 | Setzt einen laufenden Engine-Build voraus, den es nicht gibt. |
| Neues Phasenmodell | Ändert `kernel.json`, `simulation-kernel.md`, D-02 und den Preflight-Satz; das ist ein eigener Beschluss, kein Reparaturschritt. |
| `recipes.json` teilen | Über 500 Zeilen, aber kein Hotzone-Typ; solange sie nicht wächst, blockiert sie nicht. |
| Handoff-Vertrag ändern | §5 verlangt Einstimmigkeit und Freigabe. Nur die Pfade werden angelegt, kein Wort geändert. |

## Nachtrag: Tagesregel (D-66)

Die Scheibe war ohne Tag, Mahlzeit und Ertrag nicht spielbar: Das Lager hätte genau eine Mahlzeit gehalten, danach gab es keine Quelle. Entschieden als D-66, umgesetzt in `simcore/src/world_day.c`.

Vier Perspektiven: Skalierbarkeit — die Regel arbeitet je Site, nicht je Person, und bleibt damit auch bei Kohorten aggregierbar. Wartbarkeit — eine Regel an einer Stelle, Zahlen in `content/`, Hash und Save enthalten sie. Spielbarkeit — es gibt jetzt eine Schleife mit Einsatz (Nahrung tragen), Einsatzgrenze (Tageswechsel) und Verlustfall (Hungertag). Vision — die Siedlung ist der Akteur, der Spieler führt indirekt über Transport, nicht über Sammeln.

Beleg: 49 von 49 Kerntests, zehn davon neu für Tagesgrenze, Kappe, Mahlzeit, Hunger, geschlossenes Ertragsfenster und Save-Roundtrip. Die Spielscheibe gewinnt zehn Tage und verliert bei leerem Lager nachweislich im Browser.

## Nachtrag: Spieltexte und Bedienung (D-67)

Jeder Spieltext wurde gegen zwei Fragen geprüft: Kann der Spieler danach handeln, und spricht der Text über die Welt statt über die Technik? Alles Technische ist aus der Oberfläche verschwunden: kein Hash, kein Tick, kein Site-Begriff, kein Gate, keine Engine. Die Randfallprüfung bleibt, aber als eine Zeile statt als Liste.

Vier Perspektiven: Skalierbarkeit — Namen und Zahlen kommen aus `content/`, die Oberfläche rät nichts. Wartbarkeit — eine Meldung, ein Ort, keine Menüpflege. Spielbarkeit — Aktionen liegen am Weltobjekt (Staude antippen), nicht in einer Befehlsliste; ein Dialog erscheint nur bei einer anstehenden Entscheidung. Vision — der Spieler sieht die Siedlung, nicht den Kern.

## Nachtrag: Bildsprache und Zeichnungen (D-68)

Der Bestand war eine Palette und eine einzige Figur; ein Validator prüfte genau diese eine Datei. Jetzt liegen zwölf Weltzeichnungen und drei Figurenanimationen im vorhandenen Format, und der Preflight prüft alle Zeichnungen samt Abdeckung: jede Site-Regel braucht ihre Zeichnung, jede Figur ihre Animation.

Vier Perspektiven: Skalierbarkeit — Zeichnungen sind Daten, neue Sites und Fraktionen kommen ohne Codeänderung dazu. Wartbarkeit — eine Palette, ein Format, eine Prüfung; kein Binärasset, das niemand diffen kann. Spielbarkeit — die Siedlung ist sichtbar: Figuren laufen, tragen, das Feuer brennt, Tag und Nacht wechseln. Vision — kein System ohne sichtbare Wirkung.

## Nachtrag: Bedürfnisse (D-69)

Bisher war die Siedlung ein Vorrat, der einmal am Tag aß. Jetzt trägt jeder modellierte Bürger Hunger und Erholung als Zustand, und dieser Zustand entscheidet seine Handlung: gehen, essen, ruhen, arbeiten.

Vier Perspektiven: Skalierbarkeit — die Regel rechnet je Bürger in konstanten Schritten, Mahlzeiten zählen gegen die Tagesration statt zusätzlich. Wartbarkeit — eine Regelstelle, Zahlen in `content/kernel.json`, Zeichnungen als Daten. Spielbarkeit — man sieht am Feuer, wer isst und wer ruht, und der Vorrat sinkt sichtbar. Vision — Bedürfnis ist Zustand, nicht Balken; die Figur zeigt die Folge.

Grenzfälle sind getestet: leerer Vorrat (Bürger bleibt hungrig, arbeitet langsamer, Bestand wird nicht negativ), voller Hunger (zwei Rationen), Tagwechsel (Rest der Siedlung, keine Doppelbuchung), satter Bürger (isst nicht).
