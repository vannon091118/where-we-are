# Reihenfolge

Jedes Stück endet in einem headless Beleg oder es ist nicht fertig. Android und Browser werden früh als echte Buildziele verifiziert; Plattformportierung ist kein End-of-project-Schritt.

## Phase 0 — Plattform-Skelett

Gradle-Projekt mit gemeinsamem Core sowie libGDX-Launchern für Desktop (LWJGL3), Android und HTML5/GWT. Zuerst den kleinstmöglichen gemeinsamen Java-Core auf allen drei Zielen kompilieren und starten. GWT-Sprach-/API-Subset, JDK-/Gradle-Versionen und libGDX-Version werden durch diesen Prototyp festgeschrieben.

Tick, Pause, Geschwindigkeiten, RNG, Hash, Bus, Owner-Schnittstellen, Kohortenobjekt mit Zähler, SaveStore-Interface und Save der leeren Welt.

Ausgang: Desktop, Android-Emulator/echtes Gerät und Browser starten denselben leeren Zustand. Zwei headless Läufe liefern denselben Hash. Ein auf einer Plattform erstellter leerer Save kann auf den anderen Plattformen geladen werden.

## Phase 1 — Boden

Karte, Zellen, Stätten, Lots, Handsammlung, Axt-Rezept aus dem Startlager. Gemeinsamer Renderer mit Touch- und Mausnavigation.

Ausgang: die Axt liegt danach im Lagerzelt, die Inputs sind weg, der Hash ist stabil. Die Karte ist auf einem Android-Telefon und im Browser bedienbar.

## Phase 2 — Leute

Die 48 Startpersonen, Bedürfnisse, Arbeit, Auswahl-Command. Testbestand 150 Individuen mit derselben Zählregel. Kohortenpfad mit einem synthetischen Zähler von tausend, der sich nicht in Personen verwandelt, nur weil der Test „hinschaut“.

Ausgang: zehn Spieltage ohne Identitätsdrift. Abriss einer Stätte nimmt die Arbeit weg. Touch und Maus erzeugen identische Auswahl-Commands.

## Phase 3 — Werkbank

Transport, Schmiede, Eisen, Konten. Pflug-Rezept ist bekannt im Test nur, wenn die Erkenntnis gesetzt ist, und scheitert ohne Skill 40.

Ausgang: keine negative Menge, keine Münze ohne Lot, kein Verbrauch über Distanz.

## Phase 4 — Pool und Körper

Praxis, Tageswurf, Fehlschlag, Trait-Schritt, Kind. Der Spielertext nennt die Erkenntnis und den Engpass.

Ausgang: zwei Arbeiter addieren den Pool. Ein Bergmann verändert milli-Punkte Intellekt in der JSON-Schrittweite, nicht mehr.

## Phase 5 — Recht, Grenze, andere

Gesetze, Fallliste, Wache, eine fremde Fraktion mit denselben Regeln, Krieg als Command und als spätere Events.

Ausgang: `DeclareWar` allein bewegt keinen Verband. `WarDeclared` erst nach den Voraussetzungen.

## Phase 6 — Lokale Saves und Cloud

Android-Dateispeicher, Browser-IndexedDB und Desktop-SaveStore. Plattformübergreifender Save-Roundtrip, Absturztests und Replay. Danach optionale Cloud-Transport-Schnittstelle mit Zweig-/Konfliktverhalten.

Ausgang: offline spielbar auf allen Zielen. Ein divergierter Spielstand wird nicht still überschrieben oder zusammengeführt.

## Phase 7 — Last und Plattformabnahme

Profile 48, 150, 500, 10000, 100000 auf Referenzdesktop und zusätzlich repräsentativen Android-Geräten sowie Browsern. Nicht nur Tickzeit: Speicher, Renderzeit, Ladezeit, Save-Größe und thermisches Verhalten auf Mobilgeräten messen.

Ausgang: getrennte Protokolle je Ziel. 100.000 ist ein Entwurfsziel und erst nach gemessener Abnahme eine bestätigte Fähigkeit.
