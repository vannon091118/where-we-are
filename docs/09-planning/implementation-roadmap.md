# Reihenfolge

Jedes Stück endet in einem headless Beleg oder es ist nicht fertig. Was die
[Spielvision](../01-vision/game-vision.md) verlangt und wo der Stand je Aussage
liegt, steht im [Abgleich](../01-vision/vision-gap-analysis.md); die Reihenfolge
bleibt hier. Android und Browser werden früh als echte Ziele verifiziert; Plattformportierung ist kein End-of-project-Schritt.

## Phase 0 — Engine- und Core-Prototyp (Gate)

Defold-Projekt mit minimaler Szene auf Android und HTML5. Ein engine-unabhängiger C11-Kern mit C-ABI wird über eine dünne C++-Native Extension eingebunden. Lua bindet Input, Snapshot und Darstellung an. Erst die minimalen Build- und Laufzeitpfade verifizieren; noch keine Simulation ausbauen.

**Ausgang:** beide Plattformen starten, denselben Core aufrufen, einen deterministischen Test-Command verarbeiten und denselben Hash liefern. Build-Privacy, WebAssembly-Extension und lokaler Save-Adapter dokumentiert. Wenn ein Gate scheitert, Stackentscheidung zurück zur Prüfung, nicht weitere Features darauf bauen.

## Phase 1 — Boden

Karte, Zellen, Stätten, Lots, Handsammlung, Axt-Rezept aus dem Startlager. Gemeinsamer Renderer mit Touch- und Mausnavigation.

**Ausgang:** Axt im Lager, Inputs verbraucht, Hash stabil. Karte auf Android und Browser bedienbar.

## MVP-Meilenstein (D-29)

Ziel: Zehn Spieltage überleben; die Siedlung sichert 42 Nahrung pro Tag, der Spieler führt indirekt und sammelt nicht selbst. Nachweis headless plus Android plus HTML5 mit identischem Replay-Hash über gleichen Seed und gleiche Command-Folge. Basis: `content/start-state.json` (48 Personen, 36 Erwachsene, 12 Kinder) und `content/recipes.json` (knownAtStart).

**Exit-Kriterien:** D-29 (`PRAEZISIERT`) – zehn Spieltage, 42 Nahrung pro Tag, Tag 1–10 ohne Identitätsdrift, Akteur ist die Siedlung.

## Phase 2 — Leute

48 Startpersonen, Bedürfnisse, Arbeit, Auswahl-Command. Testbestand 150 Individuen. Kohortenpfad mit synthetischem Zähler von tausend, der nicht in Personen umwandelt, nur weil der Test hinsieht.

**Stand (Zyklus 17):** Bedürfnisse und die 48 Startpersonen stehen im Kern, der Prüfbestand von 150 läuft headless mit (`cpp-core/tests/test_population.c`), Kapazität 192. Arbeit am Ort ist da (`cpp-core/tests/test_work.c`), der Auswahl-Command ebenfalls (`cpp-core/tests/test_select.c`). Aus Phase 3 steht die Arbeit mit Werkzeug und Rezept: eine Sammelstätte plus Werkzeug erzeugt das Rezept-Ergebnis statt der Rohstoffladung, ohne Werkzeug passiert nichts (`cpp-core/tests/test_recipe.c`). Offen bleiben Herstellung an Feuerstelle und Schmiede (Rezepte ohne Sammelstätte), Transport, Eisen und Konten sowie der Kohortenpfad.

**Stand (Zyklus 29):** Das Könnensfeld steht (`simcore/src/world_skill.c`, `cpp-core/tests/test_skill.c`): 0–100 je Siedlung und Domäne, ein Punkt je 24 Arbeitszyklen, `2 + Können/25` Einheiten je Arbeitstakt, Fähigkeit `Können + Pool/25` (Können additiv, Pool in pool/25-Ordnung, ohne Kappe — `content/practice.json` → `ability`). Das `CRAFTABLE`-Gate ist scharf (`SIMCORE_ERR_RECIPE_LOCKED = -29`, `requires_discovery`), erkannte Rezepte liefern `Ertrag × (100 + Fähigkeit) / 100`, Save-Version 10 hält Können und Zähler. „Skill 40" für den Pflug ist damit eine erarbeitbare Größe; eine Schwelle am Rezept (`minSkill`) ist noch nicht angemeldet.

**Ausgang:** zehn Spieltage ohne Identitätsdrift. Abriss nimmt Arbeit weg. Touch und Maus erzeugen identische Auswahl-Commands.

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

Android-Dateispeicher, Browser-IndexedDB und Desktop-SaveStore. Plattformübergreifender Save-Roundtrip, Absturztests und Replay. Export/Import zuerst, danach optionale Cloud-Transport-Schnittstelle mit Zweig-/Konfliktverhalten.

**Ausgang:** offline spielbar auf allen Zielen. Divergierter Spielstand wird nicht still überschrieben oder zusammengeführt.

## Phase 7 — Online-Erweiterung (nur bei konkretem Bedarf)

Cloudflare Pages für Webausgabe. Worker-API, D1/R2/KV und Auth erst nach konkretem Feature und Free-Tier-/Kostenprüfung. Kein Server-Tick, kein per-NPC-Cloud-Aufruf.

**Ausgang:** offline-first-Vertrag, sichere Save-Revisionen, Quota-/Ausfalltests und expliziter Konfliktfall.

## Phase 8 — Last und Plattformabnahme

Profile 48, 150, 500, 10000, 100000 auf Referenzdesktop, repräsentativen Android-Geräten und Browsern. Tick, Speicher, Renderzeit, Ladezeit, Save-Größe und thermisches Verhalten messen.

**Ausgang:** getrennte Protokolle je Ziel. 100.000 ist erst nach Messung eine bestätigte Fähigkeit.
