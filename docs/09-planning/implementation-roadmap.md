# Reihenfolge

Jedes Stück endet in einem headless Beleg oder es ist nicht fertig. Was die
[Spielvision](../01-vision/game-vision.md) verlangt und wo der Stand je Aussage
liegt, steht im [Abgleich](../01-vision/vision-gap-analysis.md); die Reihenfolge
bleibt hier. Desktop-Gate 0 ist belegt; Android und Browser werden als eigene Gates verifiziert, nicht als End-of-project-Schritt.

## Phase 0 — Desktop-Host (Gate, bestanden)

Raylib 5.5 als Desktop-Host, direkt am C11-Kern mit C-ABI. Fenster, Testframe, PNG und `run.json` sind der Beleg. Defold bleibt als Zwischenstand liegen. Android und Browser sind eigene spätere Gates.

**Ausgang (belegt):** Fenster 1280×720, Raylib 5.5, OpenGL 2.1, Kern gelinkt, PNG 1280×720, Kern 308/0. Android/Browser: kein Build, keine Abnahme.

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

**Ausgang (belegt):** Atlas 125 Zeichnungen; Kernkarte 128×80, Digest-Basis `f471a9e4…`, mit Stätten `87f1e7fc…`; neun Content-Stätten auf 62/38 bis 74/42; M3-Hashes Host=CLI `de9fce07…` → `107e3228…` → `99138aeb…`; P4-Sichten 20/100/450, Klick auf Feld 63/39 = Stätte #1, Hash stabil; P5 2×/4×-HUD, Strings aus `content/strings.json`; Kern 308/0. Bilder: [P4 100 %](../09-planning/bilder/raylib-p4-world-100.png), [P5 4×](../09-planning/bilder/raylib-p5-hud-4x.png).

## Phase 1 — Boden (M3 bestanden, Karte/Handsammlung offen)

Karte, Zellen, Stätten, Lots, Handsammlung, Axt-Rezept aus dem Startlager. Die UI-Schale mit Status, Auswahl, Arbeit und Ereignissen aus dem Kern ist mit M3 belegt; Karte, Zellen und Handsammlung bleiben offen. Touch folgt mit einem mobilen Gate.

**Ausgang:** Axt im Lager, Inputs verbraucht, Hash stabil. Karte im Raylib-Host mit Maus und Tastatur bedienbar; Touch folgt mit einem mobilen Gate.

## MVP-Meilenstein (D-29)

Ziel: Zwei Spieltage überleben; die Siedlung sichert 4.375 milli-Nahrung pro Tag (42,0 Einheiten), der Spieler führt indirekt und sammelt nicht selbst. Nachweis headless plus Desktop-Host; Android und Browser erst nach ihrem Gate. Basis: `content/start-state.json` (5 Personen) und `content/recipes.json` (knownAtStart).

**Exit-Kriterien:** D-29 (`PRAEZISIERT`) – zwei Spieltage, 4.375 milli-Nahrung pro Tag, Tag 1–2 ohne Identitätsdrift, Akteur ist die Siedlung.

## Phase 2 — Leute

5 Startpersonen, Bedürfnisse, Arbeit, Auswahl-Command. Testbestand 150 Individuen. Kohortenpfad mit synthetischem Zähler von tausend, der nicht in Personen umwandelt, nur weil der Test hinsieht.

**Stand (Zyklus 17):** Bedürfnisse und die fünf Startpersonen stehen im Kern, der Prüfbestand von 150 läuft headless mit (`cpp-core/tests/test_population.c`), Kapazität 192. Arbeit am Ort ist da (`cpp-core/tests/test_work.c`), der Auswahl-Command ebenfalls (`cpp-core/tests/test_select.c`). Aus Phase 3 steht die Arbeit mit Werkzeug und Rezept: eine Sammelstätte plus Werkzeug erzeugt das Rezept-Ergebnis statt der Rohstoffladung, ohne Werkzeug passiert nichts (`cpp-core/tests/test_recipe.c`). Offen bleiben Herstellung an Feuerstelle und Schmiede (Rezepte ohne Sammelstätte), Transport, Eisen und Konten sowie der Kohortenpfad.

**Stand (Zyklus 29):** Das Könnensfeld steht (`simcore/src/world_skill.c`, `cpp-core/tests/test_skill.c`): 0–100 je Siedlung und Domäne, ein Punkt je 24 Arbeitszyklen, `2 + Können/25` Einheiten je Arbeitstakt, Fähigkeit `Können + Pool/25` (Können additiv, Pool in pool/25-Ordnung, ohne Kappe — `content/practice.json` → `ability`). Das `CRAFTABLE`-Gate ist scharf (`SIMCORE_ERR_RECIPE_LOCKED = -29`, `requires_discovery`), erkannte Rezepte liefern `Ertrag × (100 + Fähigkeit) / 100`, Save-Version 10 hält Können und Zähler. „Skill 40" für den Pflug ist damit eine erarbeitbare Größe; eine Schwelle am Rezept (`minSkill`) ist noch nicht angemeldet.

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

Desktop-SaveStore zuerst; Android-Dateispeicher und Browser-IndexedDB folgen mit ihren Gates. Save-Roundtrip, Absturztests und Replay. Export/Import zuerst, danach optionale Cloud-Transport-Schnittstelle mit Zweig-/Konfliktverhalten.

**Ausgang:** offline spielbar auf allen Zielen. Divergierter Spielstand wird nicht still überschrieben oder zusammengeführt.

## Phase 7 — Online-Erweiterung (nur bei konkretem Bedarf)

Cloudflare Pages für Webausgabe. Worker-API, D1/R2/KV und Auth erst nach konkretem Feature und Free-Tier-/Kostenprüfung. Kein Server-Tick, kein per-NPC-Cloud-Aufruf.

**Ausgang:** offline-first-Vertrag, sichere Save-Revisionen, Quota-/Ausfalltests und expliziter Konfliktfall.

## Phase 8 — Last und Plattformabnahme

Profile 5, 150, 500, 10000, 100000 auf Referenzdesktop; Android und Browser später mit eigenen Geräteprofilen. Tick, Speicher, Renderzeit, Ladezeit, Save-Größe und thermisches Verhalten messen.

**Ausgang:** getrennte Protokolle je Ziel. 100.000 ist erst nach Messung eine bestätigte Fähigkeit.
