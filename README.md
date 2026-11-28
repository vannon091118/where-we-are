# where we are

Pre-0.1. Noch kein spielbarer Build. **Gate 0 für den Desktop-Host ist belegt:** Ein eigener Raylib-Host öffnet ein Fenster mit 1280×720, zeichnet einen Testframe, schreibt ein PNG und linkt den C11-Kern direkt über sein C-ABI. Android und Browser sind später dran und nicht gebaut.

**Sandbox:** Es gibt keinen Sieg und kein Game over durch Eroberung. Die Siedlung endet nur, wenn kein Bewohner mehr lebt; Besatzung ist ein Zustand, kein Blocker (D-73).

Die Welt beginnt nicht mit dem Spieler: fünf Leute, 42,0 Einheiten Nahrung im Lager, eine Axt aus vorhandenen Gütern und ein Pflug, der erst entsteht, wenn Wissen, Schmied, Material und Arbeit vorhanden sind.

## Architektur

- **Host:** Raylib 5.5, statisch, OpenGL 2.1, Fenster und Darstellung. D-71.
- **Simulationskern:** engine-unabhängig, C11 mit C-ABI, deterministische Regeln, Commands, Events, RNG, Weltzustand und Snapshots. Der Host linkt ihn direkt; es gibt keine zweite Regelquelle.
- **Defold:** bleibt als Zwischenstand liegen, ist aber nicht der aktuelle Host. D-34 und D-49 sind durch D-71 ersetzt.
- **Weltmaßstab:** Individuen und Kohorten werden hybrid verarbeitet. Beobachtung darf keine Personen erschaffen.
- **Wissen:** gemeinsamer Siedlungspool ohne persönliche Obergrenze; Wissen allein erzeugt keine Produktionsfähigkeit.
- **Persistenz:** lokale Spielstände zuerst, plattformneutral und offline nutzbar. Cloud-Sync ist optional.
- **Cloud ist nicht die Simulation:** keine Tick- oder NPC-Aufrufe zum Server.

## Gate-0-Beleg

![Gate-0-Fenster](docs/09-planning/bilder/gate0-window.png)

- `host/main.c` und `host/Makefile` bauen den Host gegen `cpp-core/build/libsimcore.a` und die gepinnte `libraylib.a`.
- `artifacts/evidence/M0/window.png` ist 1280×720; `artifacts/evidence/M0/run.json` nennt Raylib 5.5, OpenGL 2.1, Fenstergröße und `core: linked`.
- Der Kern meldet **304 bestanden, 0 fehlgeschlagen**.
- Der Testframe zeigt noch keinen Spielstand. Er beweist Fenster, Grafik und Kern-Link, keine Simulation.

## Bauen und prüfen

```bash
python scripts/fetch_raylib.py
make -C cpp-core all
make -C host
./host/build/where-we-are-host.exe
```

Auf Windows liegt die Toolchain in `tools/w64devkit` (nicht versioniert); vor dem Bauen `export PATH="$PWD/tools/w64devkit/bin:$PATH"`. Raylib wird einmalig mit `PLATFORM=PLATFORM_DESKTOP RAYLIB_LIBTYPE=STATIC GRAPHICS=GRAPHICS_API_OPENGL_21` gebaut; der Pin steht in `scripts/raylib-pin.json`.

`scripts/preflight.ps1 -Strict` delegiert an `scripts/preflight.py`. Zweimal hintereinander auf sauberem Baum ist das Minimum. Ein Lauf mit WARN ist kein bestandener Lauf.

## Was noch nicht existiert

Es gibt keine bedienbare Spiel-UI im Raylib-Host, keine Bevölkerungs- oder Produktionssimulation im Host, keine SaveStore-Adapter, keinen Android- oder Browser-Build und keine Plattformabnahme. Die Zehn-Tage-Scheibe läuft weiterhin über `preview/server.py` und den echten Kern; das ist eine Spielscheibe über dem C-Kern, kein Engine-Build. Android- und Browser-Unterstützung sind Ziele, keine gemessenen Builds.

Der nächste Schritt ist der Host-Simulationsstart: Welt aus `content/`, fester Tick, Ansicht und erster Frame aus dem Kern. Danach folgen die 480×270-Pipeline und die UI nach D-67.
