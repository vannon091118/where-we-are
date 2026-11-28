# Tests

Pre-0.1 prüft aktuell Dokumente und JSON, nicht das Spiel. Ein erfolgreicher Dokumenten-Preflight ist kein Engine-Build und kein Simulationsbeweis.

## Gate 0: Engine- und Core-Prototyp

Vor dem ersten Gameplay-System muss ein minimales Defold-Projekt beweisen, dass derselbe engine-unabhängige C11-Core auf Android und im Browser aufgerufen werden kann.

1. Defold-Projekt baut und startet auf einem Android-ARM64-Ziel.
2. HTML5-Build startet in einem echten Browser mit dem nicht-threaded `wasm-web`-Ziel.
3. Dieselbe C-Quellbasis wird auf beiden Zielen gebaut und über dieselbe kleine Extension-API aufgerufen.
4. Kein Thread ist Voraussetzung für Korrektheit. Ein optionaler `wasm_pthread-web`-Build ist ein gesonderter späterer Profilversuch mit funktionierendem `wasm-web`-Fallback.
5. Seed plus identische Command-Sequenz ergeben auf Android und Browser denselben kanonischen Hash.
6. Touch und Maus erzeugen denselben fachlichen Test-Command.
7. Ein lokaler Test-Save lässt sich exportieren, auf der anderen Plattform importieren, laden und offline fortsetzen.
8. Der Buildweg dokumentiert Toolchain-Versionen, Extension-Artefakte, Quellcodefluss und ob der Defold-Cloud-Builder oder ein privater Builder verwendet wurde.
9. Screenshots und Runtime-Logs stammen aus den echten Ziel-Builds.

Gate 0 ist nicht bestanden, wenn nur Editor oder Desktop laufen. Fehlende Plattformbelege werden als BLOCK/NO-GO dokumentiert. Bei Scheitern wird D-34 neu bewertet, nicht durch zusätzliche Features überdeckt.

## Simulation nach Gate 0

1. Hash zweimal ohne Commands: identisch.
2. Dieselbe Command-Folge zweimal: identisch, einschließlich `SelectCohortMember`.
3. Kamera und UI ändern den Hash nicht.
4. Zählgleichheit nach Individualisieren und Zurücklegen.
5. Axt aus Startgütern ohne negative Lots.
6. Pflug ohne Erkenntnis `plow`: keine Herstellung.
7. Pflug mit Erkenntnis, aber ohne Schmiedekunst 40: keine Herstellung.
8. Der Praxispool hat keine persönliche Obergrenze; zwei Bauern addieren Beiträge.
9. Save mitten in `IN_TRANSIT` erhält den offenen Vorgang.
10. Beschädigtes Save-Segment wird erkannt; der letzte gültige Stand bleibt wiederherstellbar.
11. Zwei offline divergierte Saves überschreiben einander nicht.

## Profiling und Skalierung

Profile 48, 150, 500, 10.000 und 100.000 Einwohner sind getrennte Läufe. Zu protokollieren sind Gerät/CPU, OS und Browser, Defold-Version, Compiler/Build-Target, Median, p95, maximaler Tick, Speicher, Renderzeit, Ladezeit und Save-Größe. Auf Mobilgeräten zusätzlich Temperatur-/Throttling-Verhalten und längere Laufzeitprofile.

`wasm-web` und `wasm_pthread-web` sind getrennte Zielvarianten. Cross-origin isolation ist eine Hosting-Anforderung für den Thread-Build und darf nicht stillschweigend vorausgesetzt werden. Ohne Protokoll kein „besteht“ und keine Aussage, dass 100.000 Einwohner bereits unterstützt werden.

DOM-Tests sind kein Simulationsbeweis. Visuelle Abnahme braucht Screenshots aus dem echten Engine-Runtime-Build.

## Spielscheibe im Browser

`python3 preview/server.py` startet Port 3000. Die Seite führt den echten Kern aus (`cpp-core/build/simcore_cli`); der Server rechnet nichts. Sie zeigt die Zehn-Tage-Scheibe: 48 Menschen, 42 Nahrung pro Tag, Staude antippen und Beeren ins Lager tragen, Tag weiter. Ein Hungertag beendet den Lauf, zehn überstandene Tage gewinnen.

Die Seite zeichnet die Welt aus `assets/` (JSON plus Palette, ganzzahlig skaliert) und animiert Figuren, Feuer und Feld; Tag und Nacht folgen dem Spielstand. Bürger zeigen Hunger und Erholung: Die Zeichnung folgt der Handlung aus dem Kern (gehen, essen, ruhen), nicht einem Timer. Die Karte kommt aus `assets/atlas` (Zelle 16 px, 2× gezeichnet); Wege rechnet A* auf den blockierten Zellen. Der Ernte-Klick läuft über die Kachel der Staude und bucht den Transfer im Kern. Sie meldet das Ergebnis der Randfallprüfung als eine Zeile und prüft dabei: Tagesgrenze, Ertragskappe, Mahlzeit, Hunger ohne negativen Bestand, abgelehnter Transfer, unbekannte Site, geschlossenes Ertragsfenster, Hash-Gleichheit zweier Läufe und Save/Load-Gleichheit.

Das ist kein Gate-0-Beleg. Es gibt keinen Defold-Build und keine Personen-Simulation; die Plattformabnahme bleibt offen.
