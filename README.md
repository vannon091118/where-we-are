# where we are

Pre-0.1. Noch kein vollständiger Spielbuild. **Gate 0, M1 und M2 sind für den Desktop-Host belegt:** Ein eigener Raylib-Host baut die Welt aus `content/`, fährt Ticks über das C-ABI des C11-Kerns, rendert in 480×270 und ist mit M2 erstmals per Maus und Tastatur bedienbar. Android und Browser sind später dran und nicht gebaut.

**Sandbox:** Es gibt keinen Sieg und kein Game over durch Eroberung. Die Siedlung endet nur, wenn kein Bewohner mehr lebt; Besatzung ist ein Zustand, kein Blocker (D-73).

Die Welt beginnt nicht mit dem Spieler: fünf Leute, 42,0 Einheiten Nahrung im Lager, eine Axt aus vorhandenen Gütern und ein Pflug, der erst entsteht, wenn Wissen, Schmied, Material und Arbeit vorhanden sind.

## Architektur

- **Host:** Raylib 5.5, statisch, OpenGL 2.1, Fenster und Darstellung. `host/sim_host.c` liest nur Views, schickt Commands und linkt den Kern direkt; `host/view.c` zeichnet 480×270, `host/world.c` baut die Welt. D-71.
- **Simulationskern:** engine-unabhängig, C11 mit C-ABI, deterministische Regeln, Commands, Events, RNG, Weltzustand und Snapshots. Der Host linkt ihn direkt; es gibt keine zweite Regelquelle.
- **Defold:** bleibt als Zwischenstand liegen, ist aber nicht der aktuelle Host. D-34 und D-49 sind durch D-71 ersetzt.
- **Weltmaßstab:** Individuen und Kohorten werden hybrid verarbeitet. Beobachtung darf keine Personen erschaffen.
- **Wissen:** gemeinsamer Siedlungspool ohne persönliche Obergrenze; Wissen allein erzeugt keine Produktionsfähigkeit.
- **Persistenz:** lokale Spielstände zuerst, plattformneutral und offline nutzbar. Cloud-Sync ist optional.
- **Cloud ist nicht die Simulation:** keine Tick- oder NPC-Aufrufe zum Server.

## Desktop-Beleg: Gate 0 bis M2

![Gate-0-Fenster](docs/09-planning/bilder/gate0-window.png)

Gate 0 beweist Fenster, Grafik und Kern-Link. M1 zeigt den ersten Spielstand aus dem Kern; M2 rendert 480×270 in ein 2×-Letterbox-Fenster und ist bedienbar:

![M2-Interaktion](docs/09-planning/bilder/raylib-m2-interaction.png)

- `scripts/gen_host_content.py` erzeugt aus `content/` den C-Header sowie M1-/M2-Sequenzen; `host/world.c` baut die Welt über `simcore_*`. `host/main.c` ist durch den Host ersetzt.
- `host/Makefile` baut gegen `cpp-core/build/libsimcore.a` und die gepinnte `libraylib.a`.
- M1 fährt 144 Ticks und schreibt `raylib-m1-start.png`, `raylib-m1-end.png` und `raylib-m1-run.json`; Host und CLI liefern Start `528ecc79…`, Ende `19fdcd86…`.
- M2 schreibt `raylib-m2-scaled.png`, `raylib-m2-interaction.png` und `raylib-m2-run.json`: 480×270-Inhalt 2× in 1280×720 (Viewport 960×540, Letterbox 160/90), Klicks `+12`, `P2`, `+12`; Hash `528ecc79…` → `7c21bb56…` → `007ad46e…`.
- Details: [M1-Beleg](docs/08-validation/raylib-m1-evidence.md), [M2-Beleg](docs/08-validation/raylib-m2-evidence.md).
- Der Kern meldet **304 bestanden, 0 fehlgeschlagen**.
- M2 ist die erste Bedienung, keine vollständige Spiel-UI; Kamera, Karte und Touch folgen in M3/mobilen Gates.

## Bauen und prüfen

```bash
python scripts/fetch_raylib.py
make -C cpp-core all
make -C host
./host/build/where-we-are-host.exe --demo
python scripts/verify_m2.py
```

`./host/build/where-we-are-host.exe` öffnet den interaktiven Lauf (Maus: `+1 Tick`/`+12 Ticks`/Bürger; Tastatur: `LEER`, `RECHTS`, `1`–`5`).

Auf Windows liegt die Toolchain in `tools/w64devkit` (nicht versioniert); vor dem Bauen `export PATH="$PWD/tools/w64devkit/bin:$PATH"`. Raylib wird einmalig mit `PLATFORM=PLATFORM_DESKTOP RAYLIB_LIBTYPE=STATIC GRAPHICS=GRAPHICS_API_OPENGL_21` gebaut; der Pin steht in `scripts/raylib-pin.json`.

`scripts/preflight.ps1 -Strict` delegiert an `scripts/preflight.py`. Zweimal hintereinander auf sauberem Baum ist das Minimum. Ein Lauf mit WARN ist kein bestandener Lauf.

## Was noch nicht existiert

Es gibt noch keine vollständige Spiel-UI im Raylib-Host: keine Kamera, keine Karte, keinen SaveStore-Adapter, keinen Android- oder Browser-Build und keine Plattformabnahme. M2 bietet die erste Bedienung (Ticks, Bürgerauswahl) im 480×270-Letterbox-Fenster. Die Zehn-Tage-Scheibe läuft weiterhin über `preview/server.py` und den echten Kern; das ist eine Spielscheibe über dem C-Kern, kein Engine-Build. Android- und Browser-Unterstützung sind Ziele, keine gemessenen Builds.

Der nächste Schritt ist M3: UI-Schale mit Status, Auswahl, Arbeit und Ereignissen aus dem Kern, ohne Regel in der Oberfläche.
