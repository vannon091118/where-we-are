# Reihenfolge

Jedes Stück endet in einem headless Beleg oder es ist nicht fertig. Was die
[Spielvision](../01-vision/game-vision.md) verlangt und wo der Stand je Aussage
liegt, steht im [Abgleich](../01-vision/vision-gap-analysis.md); die Reihenfolge
bleibt hier. Desktop-Gate 0 ist belegt; Android und Browser werden als eigene Gates verifiziert, nicht als End-of-project-Schritt.

Der aktuelle, gegen den Code geprüfte Aufgabenstand A0–A8.4 steht in
[task-status.md](task-status.md); offene Tasks werden dort mit Beleg geführt.

## Phase 0 — Desktop-Host (Gate, bestanden)

Raylib 5.5 als Desktop-Host, direkt am C11-Kern mit C-ABI. Fenster, Testframe, PNG und `run.json` sind der Beleg. Defold ist Archiv (D-79). Android und Browser sind eigene spätere Gates.

**Ausgang (belegt):** Fenster 1280×720, Raylib 5.5, OpenGL 2.1, Kern gelinkt, PNG 1280×720. Android/Browser: kein Build, keine Abnahme.

## M1 — Host-Simulationsstart (bestanden)

Der Host baut die Welt aus `content/` über das C-ABI auf und fährt eine feste 144-Tick-Sequenz. Der Content-Generator erzeugt C-Header und CLI-Sequenz aus derselben Quelle; der Host liest Start- und Endzustand aus Kern-Views, schreibt zwei PNGs und `run.json`. Es gibt keine Bedienung und keine zweite Simulation.

**Ausgang (belegt):** 4 Rezepte, 8 Entdeckungen, 9 Stätten, 5 Bürger; Bürger 1 am Baum; Tick 0/Tag 0 → Tick 144/Tag 1; Ast 60 → 6.060 milli, Beeren 42.000 → 87.625 milli; Host- und CLI-Hash identisch (`528ecc79…` → `19fdcd86…`). Bilder: [Start](../09-planning/bilder/raylib-m1-start.png), [Ende](../09-planning/bilder/raylib-m1-end.png); Details im [M1-Beleg](../08-validation/raylib-m1-evidence.md).

## M2 — 480×270-Renderpuffer und erste Bedienung (bestanden)

Der Host zeichnet in eine 480×270-Textur und präsentiert sie mit Nearest-Neighbor und ganzzahliger Skalierung zentriert im Fenster; 1280×720 ergibt 2× und 160/90-Letterbox. `+1 Tick`, `+12 Ticks` und die Bürgerzeilen sind klickbar, die Tasten `LEER`, `RECHTS` und `1`–`5` sind Äquivalente. Die Demo benutzt denselben Bildschirm-→Virtuell-Pfad wie die Maus; Klicks in der Letterbox werden ignoriert.

**Ausgang (belegt):** Klickfolge `+12` → `P2` → `+12`, 24 Ticks, P2 ausgewählt; Host- und CLI-Hashes identisch (`528ecc79…` → `7c21bb56…` → `007ad46e…`). Bilder: [skaliert](../09-planning/bilder/raylib-m2-scaled.png), [Interaktion](../09-planning/bilder/raylib-m2-interaction.png); Details im [M2-Beleg](../08-validation/raylib-m2-evidence.md).

## M3 — UI-Schale (bestanden)

Status, Auswahl, Arbeit und Ereignisse kommen aus Kern-Views; die Oberfläche trifft keine fachliche Entscheidung. Die Statusleiste zeigt Tag/Tick, Bürger, Vorratslage und Lager, die Auswahl zeigt die Kernwerte einer Person, der Arbeitsbereich setzt `SIMCORE_CMD_ASSIGN_WORK`, und der Ereignisbereich liest `simcore_get_event`. Der 480×270-Renderpuffer, die ganzzahlige Letterbox und der Klickpfad aus M2 bleiben unverändert.

**Ausgang (belegt):** P2 auswählen, Arbeit #4 setzen, 288 Ticks/Tag 2; ein Kernereignis (`Zuflucht`, Region 1). Host- und CLI-Hashes identisch (`de9fce07…` → `107e3228…` → `99138aeb…`). Mausabbildung für 960×540, 1280×720 und 1920×1080 geprüft. Bilder: [Schale](../09-planning/bilder/raylib-m3-shell.png), [Interaktion](../09-planning/bilder/raylib-m3-interaction.png), [Ereignisse](../09-planning/bilder/raylib-m3-events.png); Details im [M3-Beleg](../08-validation/raylib-m3-evidence.md).

## M4 — Visuelle Systeme (bestanden)

P0 legt die Verträge und Entscheidungen D-72, D-74, D-75 und D-76 fest. P1 baut den Assetatlas und den C-Loader, P2 holt das Gelände in den Kern, P3 macht Content-Koordinaten und Kern-Footprints zur einzigen Stättenposition, P4 baut Weltbild, Kamera, Chunks und Figuren, P5 trennt Weltpuffer und Bildschirm-UI. Die Preview bleibt eingefroren und liest Kern-Views. Belege: [Darstellungsvertrag](../07-engine/presentation-contract.md), [Assetvertrag](../07-engine/asset-contract.md), [Gelände und Stättenposition](../03-world/terrain-and-placement.md), [M4-Beleg](../08-validation/raylib-m4-evidence.md).

**Ausgang (belegt):** Atlas 226 Zeichnungen (Figuren-Assets seit dem Visual-Paket); Kernkarte 128×80, Digest mit Stätten `87f1e7fc…`; neun Content-Stätten auf 62/38 bis 74/42; M3-Hashes Host=CLI `de9fce07…` → `107e3228…` → `99138aeb…`; P4-Sichten 20/100/450, Klick auf Feld 63/39 = Stätte #1, Hash stabil; P5 2×/4×-HUD, Strings aus `content/strings.json`; Kern 335/0 (M4-Stand; aktueller Lauf grün, [Taskstatus](task-status.md)). Bilder: [P4 100 %](../09-planning/bilder/raylib-p4-world-100.png), [P5 4×](../09-planning/bilder/raylib-p5-hud-4x.png).

## M3.1 — Grund-UI in S0 (bestanden)

Die neue Detailmatrix beginnt mit einer commandfreien Grund-UI: Statusleiste,
Welt, Inspektor und Werkzeugleiste aus Kern-Views, Pixel Operator 8/16 px,
Umlaute, Fokus/Disabled/Grund und deutsche Texte. S0 bleibt bei Tick 0; es gibt
keinen Command, keine Auswahl und keine Arbeit. Der 480×270-Puffer, die
ganzzahlige Skalierung und die Letterbox aus M2 bleiben der Renderpfad.

**Ausgang (belegt):** 75 UI-Widgets in drei Auflösungen (960×540, 1280×720,
1920×1080), alle Texte passen, keine Panel-/Karten-/Werkzeugüberlappung; 5
Bürger, 9 Stätten, 23 Ressourcen, 12 Regionen; Kernhash `528ecc79…`, keine
Commands. Pixel-SHA `57780632…`, `22cddbd1…`, `470eaf47…`; der damalige
S0-Verifier meldete PASS, der aktuelle Verifier prüft S1/S2. Bilder:
[960×540](../09-planning/bilder/raylib-m3.1-s0-960x540.png),
[1280×720](../09-planning/bilder/raylib-m3.1-s0-1280x720.png),
[1920×1080](../09-planning/bilder/raylib-m3.1-s0-1920x1080.png); Details im
[M3.1-Beleg](../08-validation/raylib-m3.1-evidence.md).

## M3.2 — Auswahl/Lage mit S1/S2 (bestanden)

Figur, Site und Raum sind in der 480×270-Welt per Klick auswählbar; die
Trefferfläche ist das gezeichnete Rect, der Klick läuft durch die
Letterbox-Abbildung. Der Inspektor liest Person, Stätte und Raum aus den
Kern-Views; die Ursache steht zusätzlich direkt am Weltobjekt. Ein echter
Weg-Raum entsteht über `SIMCORE_CMD_BUILD_ROOM`. S1 und S2 laufen als
echte Command-Sequenzen mit Seed, Allowlist, erwarteten Diffs und
Wiederholung.

**Ausgang (belegt, am 29.11. neu erzeugt):** M3.2-Start `db185850…`; S1
Tick 144/Tag 1, Tagesration 4.375, Lager 37.625, Staude 50.000, Hash
`b399511c…`; S2 Tick 194/Tag 1, 100-Punkte-Arbeitszyklus 2 → 3,
Transfer 1.000, Mahlzeit 875, Hash `aaaac9dc…`. Je Sequenz neun PNGs/UI-Dumps in drei
Auflösungen; 18 Bilder gesichtet, `scripts/verify_sequence.py --repeat`
PASS. Details im [M3.2-Beleg](../08-validation/raylib-m3.2-evidence.md).

## M3.3 — Arbeit und Bauen (bestanden)

Die Werkzeugleiste öffnet zwei echte Command-Pfade. „Arbeit“ nimmt die
gewählte Person und weist sie per Klick an einer Arbeits-Site zu
(`SIMCORE_CMD_ASSIGN_WORK`). „Bauen“ baut den ausgewiesenen Bauplatz 7,0
als Weg (`SIMCORE_CMD_BUILD_ROOM`, Raum 2, 1 Ast). Der Bauplatz ist ein
sichtbares Weltobjekt mit Kern-Trockenlauf; nach dem Bau verschwindet er,
und das Werkzeug wird gesperrt. Damals gab es keine Karte, keine Kamera und keine freie Raumtyp-Auswahl. Karte und Kamera liefert M4; freie Platzierung und Arbeit am Weltklick folgten in M5 und sind dort belegt; der M5.3-Live-Nachweis ist in M5 belegt.

**Ausgang (belegt):** M3.3 startet auf dem M3.2-Zustand `6df07a3a…`. S3
setzt Person 1 von Baum #2 an Staude #4 (Arbeitsplatz 2 → 4) und baut Weg
#2 auf Feld 7,0 (Räume 1 → 2, Ast 59 → 58, Stein 80). S3 endet Tick 0 mit
Hash `c0f3e224…`; neun PNGs/UI-Dumps in 960×540, 1280×720 und 1920×1080
zeigen Werkzeugfokus, Bauplatz und Raum 2. `scripts/verify_m33.py --repeat`
PASS; S1/S2 und die 1280×720-M3.3-Belege bleiben byte-identisch.
Details im [M3.3-Beleg](../08-validation/raylib-m3.3-evidence.md).

## M3.4 — Bedürfnisse und Wissen (headless und sichtbar belegt)

S5 belegt die Kette Hunger → Essen → Ruhen am Kern: Ab Essensschwelle geht
die Person zum Feuer, der Kern bucht die Mahlzeit aus dem Lager und zählt
sie gegen die Tagesration; bei niedriger Erholung ruht sie. `provisions.fed`
liest die bereits gebuchten Mahlzeiten, ohne einen zweiten Speicher
anzulegen. Nach 100 Ticks sind fünf Mahlzeiten zu 875 Milli gebucht, das
Lager fällt von 42.000 auf 37.625.

S6 belegt die **physische** Kette Holz/Stein/Eisen. Die Siedlung trägt Äste
und Stein von ihren Stätten, sammelt Feuerstein über ein Rezept, baut
Spitzhacke und Amboss aus den vorhandenen Materialien, macht am Feuer
Holzkohle, haut mit der Spitzhacke Erz und schmiedet am Amboss einen
Eisenbarren. Jeder Schritt ist eine echte Rezeptbuchung mit Werkzeug und
Material; nach Tick 0 gibt es keine `add`-Buchung. Wissen wächst nur aus
diesen Arbeitstakten, der Tageswurf erkennt den Verzimmerten Schacht, und
erst die Freischaltung erlaubt das Rezept. Es verbraucht sechs Holz und
liefert nicht die Basis 2.000, sondern bei Fähigkeit 384 **9.680**
Einheiten — die Erkennung wirkt auf den Ertrag.

**Ausgang (belegt):** S5 Tick 100, `fed = 4.375`, Lager 37.625, Hash
`a8c29691…`. S6 Tick 3.415, Barren 1.000, Extraktionspool 9.510,
Erkenntnis id 4, Baum 24.000 → 18.000 → 16.000 → **0** Äste, Hash `c2c71274…`
(der frühere Wert `653b10cd…` gehört zum Stand vor O-014). `scripts/verify_m34.py --repeat` PASS,
beide JSON-Belege byte-identisch.

Die sichtbare Fläche ist über **S4** belegt: echte Arbeit am Busch, an Baum
und Stein, die Rezepte 19/15/10/12, 4.490 Ticks und die Auswahl der
Personen über die M3.4-Zeilen. Bei Tick 4.490 zeigt sie den erarbeiteten
Extraktionspool, die Erkenntnis **Verzimmerter Schacht** und das freie
Rezept 14. Neun PNGs/UI-Dumps in 960×540, 1280×720 und 1920×1080 sowie
`scripts/verify_m34_visible.py --repeat` sind PASS. M3.3 bleibt byte-
identisch. Details im [M3.4-Beleg sichtbar](../08-validation/m34-visible-evidence.md)
und [headless](../08-validation/m34-headless-evidence.md).

## M5 — Spielbarkeit im Weltbild (M5.0–M5.5 belegt)

Arbeit und Bauen am Stättenklick, freie Platzierung über `simcore_plan_room`,
Räume im Weltbild und der Inspektor laufen im Live-Host. Der Live-Loop tickt den
Kern; Arbeit und Bauen senden echte Commands; die Oberfläche führt keine Regel.
Parity-Matrix, Dateien und Abnahmekriterien: [m5-scope.md](m5-scope.md).

**Stand 30.11.2026:** M5.0–M5.5 sind im Host verdrahtet und belegt; die
M5.3-Dachprüfung ist Teil des `scripts/verify_m5.py`-Gates und zusätzlich in `scripts/verify_roof_lod.py` PASS.
`--m51-check` belegt den sichtbaren Kernfehler `-18` und Person 2 an Stätte 4
(`267a11f7…`), `--m52-check` baut Haus, Feld und Werkstatt (`da86f357…`) und
misst Kosten, belegte Felder sowie die Dachordnung. Räume sind sichtbar und
anklickbar; HUD, Inspektor, Ereignispanel und Rezeptauswahl lesen Kern-Views.
Der Ereignisbeleg tickt eine getrennte Welt bis Tick 288 und zeigt ein echtes
Ereignis (Art 3, Region 1). Die Bildmatrix Arbeit/Bau/Dach liegt in 480×270,
960×540 und 1920×1080 vor. `scripts/verify_m50.py` und
`scripts/preflight.py` melden PASS; `scripts/verify_m5.py` und
`scripts/verify_roof_lod.py` melden PASS, der Kern-Testlauf ist grün ([Taskstatus](task-status.md)). Details und Grenzen:
[M5-Beleg](../08-validation/m5-evidence.md). Die First-/Traufenkonstruktion
ist in `host/world_roof_view.c` umgesetzt und mit Bildkoordinaten,
`verify_roof_lod.py` und der negativen Probe belegt. **Offen:**
Android-/Browser-Save, M7 und Touch. Der Desktop-SaveStore ist in Phase 6
umgesetzt und belegt.
M5.0 bleibt der Hash-Beleg für den Live-Tick.

## M6 — Wege, Agenten, Transport, LOD (bestanden)

Der Kern liefert seit M6 einen begehbaren Weg, 20 Agentenpositionen mit
Richtung und Fortschritt, vier Wear-Stufen, Trägerkapazität und Cargo sowie
einen Save-Roundtrip. Der Host interpoliert die Kernroute nur und zeichnet im
Fern-LOD nur sichtbare Agenten. `scripts/verify_m6.py` meldet PASS für Route,
Agenten, Wear, Transport, LOD und Save-Parität; der Host-Hash ist
`d43fac48f6f8…`. Belege: [M6-Kern](bilder/m6-core.json),
[M6-Live](bilder/m6-live.json) und vier LOD-Bilder
`m6-agents-20/45/100/450.png`. M6 ist post-MVP; die M5.3-Dachprüfung ist im
M5-Verifier und zusätzlich in der eigenen `scripts/verify_roof_lod.py`-Abnahme belegt.

## Phase 1 — Boden (M3.2/M3.3/M4/M5/M6 bestanden, Zellen offen, Holzlimit belegt)

Karte, Zellen, Stätten, Lots, Handsammlung, Axt-Rezept aus dem Startlager. Die Grund-UI mit Status, Welt, Inspektor und Werkzeugleiste, die Auswahl/Lage (M3.2) sowie Arbeit, ein fester Bauplatz (M3.3), Karte/Weltbild (M4), die M5-Scheibe (Arbeit am Weltklick, freie Platzierung, Räume, Panels, HUD) und M6 (Wege, Agenten, Transport, LOD) sind belegt; Zellen bleiben offen, das Holzlimit ist belegt. Touch folgt mit einem mobilen Gate.

**Ziel:** Axt im Lager, Inputs verbraucht, Hash stabil. Karte im Raylib-Host mit Maus und Tastatur bedienbar; Touch folgt mit einem mobilen Gate. Die Karte liefert M4, die Auswahl M3.2.

## MVP-Meilenstein (D-29)

Ziel: Zwei Spieltage überleben; die Siedlung sichert 4.375 milli-Nahrung pro Tag (42,0 Einheiten), der Spieler führt indirekt und sammelt nicht selbst. Nachweis headless plus Desktop-Host; Android und Browser erst nach ihrem Gate. Basis: `content/start-state.json` (5 Personen) und `content/recipes.json` (knownAtStart).

**Exit-Kriterien:** D-29 (`PRAEZISIERT`) – zwei Spieltage, 4.375 milli-Nahrung pro Tag, Tag 1–2 ohne Identitätsdrift, Akteur ist die Siedlung.

## Phase 2 — Leute

5 Startpersonen, Bedürfnisse, Arbeit, Auswahl-Command. Testbestand 150 Individuen. Kohortenpfad mit synthetischem Zähler von tausend, der nicht in Personen umwandelt, nur weil der Test hinsieht.

**Stand (Zyklus 17):** Bedürfnisse und die fünf Startpersonen stehen im Kern, der Prüfbestand von 150 läuft headless mit (`cpp-core/tests/test_population.c`), Kapazität 192. Arbeit am Ort ist da (`cpp-core/tests/test_work.c`), der Auswahl-Command ebenfalls (`cpp-core/tests/test_select.c`). Aus Phase 3 steht die Arbeit mit Werkzeug und Rezept: eine Sammelstätte plus Werkzeug erzeugt das Rezept-Ergebnis statt der Rohstoffladung, ohne Werkzeug passiert nichts (`cpp-core/tests/test_recipe.c`). Offen bleiben Herstellung an Feuerstelle und Schmiede (Rezepte ohne Sammelstätte), Transport, Eisen und Konten sowie der Kohortenpfad.

**Stand (Zyklus 29):** Das Könnensfeld steht (`simcore/src/world_skill.c`, `cpp-core/tests/test_skill.c`): 0–100 je Siedlung und Domäne, ein Punkt je 24 Arbeitszyklen, `2 + Können/25` Einheiten je Arbeitstakt, Fähigkeit `Können + Pool/25` (Können additiv, Pool in pool/25-Ordnung, ohne Kappe — `content/practice.json` → `ability`). Das `CRAFTABLE`-Gate ist scharf (`SIMCORE_ERR_RECIPE_LOCKED = -29`, `requires_discovery`), erkannte Rezepte liefern `Ertrag × (100 + Fähigkeit) / 100`, Save-Version 15 (`SAVE_VERSION` in `simcore/src/world_save_internal.h`) hält Können und Zähler. „Skill 40" für den Pflug ist damit eine erarbeitbare Größe; eine Schwelle am Rezept (`minSkill`) ist noch nicht angemeldet.

**Ausgang:** zwei Spieltage ohne Identitätsdrift. Abriss nimmt Arbeit weg. Maus und Tastatur erzeugen identische Auswahl-Commands.

## Phase 3 — Werkbank

Transport, Schmiede, Eisen, Konten. Pflug-Rezept ist nur bekannt, wenn Erkenntnis gesetzt ist, und scheitert ohne Skill 40.

**Ausgang:** keine negative Menge, keine Münze ohne Lot, kein Verbrauch über Distanz.

## Phase 4 — Pool und Körper

Praxis, Tageswurf, Fehlschlag, Trait-Schritt, Kind. Spielertext nennt Erkenntnis und Engpass.

**Ausgang:** zwei Arbeiter addieren den Pool. Körperwerte halten die definierte Schrittweite.

## Phase 5 — Recht, Grenze, andere

Gesetze, Fallliste, Wache, fremde Fraktion mit denselben Regeln, Krieg als Command und spätere Events.

**Ausgang:** DeclareWar allein bewegt keinen Verband. WarDeclared erst nach Voraussetzungen.

## Phase 6 — Lokale Saves

Desktop-SaveStore zuerst; Android-Dateispeicher und Browser-IndexedDB folgen mit ihren Gates. Der Desktop-Adapter steht mit drei Slots, Live-Menü (F5), atomarem Ersatz und Korruptions-/Abbruchtest (`--save-check`, `scripts/verify_save_store.py`). Save-Roundtrip und Replay sind belegt; Export/Import und die optionale Cloud-Transport-Schnittstelle mit Zweig-/Konfliktverhalten bleiben offen.

**Ausgang:** offline spielbar auf allen Zielen. Divergierter Spielstand wird nicht still überschrieben oder zusammengeführt.

## Phase 7 — Online-Erweiterung (nur bei konkretem Bedarf)

Cloudflare Pages für Webausgabe. Worker-API, D1/R2/KV und Auth erst nach konkretem Feature und Free-Tier-/Kostenprüfung. Kein Server-Tick, kein per-NPC-Cloud-Aufruf.

**Ausgang:** offline-first-Vertrag, sichere Save-Revisionen, Quota-/Ausfalltests und expliziter Konfliktfall.

## Phase 8 — Last und Plattformabnahme

Profile 5, 150, 500, 10000, 100000 auf Referenzdesktop; Android und Browser später mit eigenen Geräteprofilen. Tick, Speicher, Renderzeit, Ladezeit, Save-Größe und thermisches Verhalten messen.

**Ausgang:** getrennte Protokolle je Ziel. 100.000 ist erst nach Messung eine bestätigte Fähigkeit.
