# where we are

Pre-0.1. Noch kein bedienbarer Spielbuild. **Gate 0 und M1 sind für den Desktop-Host belegt:** Ein eigener Raylib-Host baut die Welt aus `content/`, fährt 144 Ticks über das C-ABI des C11-Kerns und schreibt Start-/End-PNG sowie `run.json`. Android und Browser sind später dran und nicht gebaut.

**Sandbox:** Es gibt keinen Sieg und kein Game over durch Eroberung. Die Siedlung endet nur, wenn kein Bewohner mehr lebt; Besatzung ist ein Zustand, kein Blocker (D-73).

Die Welt beginnt nicht mit dem Spieler: fünf Leute, 42,0 Einheiten Nahrung im Lager, eine Axt aus vorhandenen Gütern und ein Pflug, der erst entsteht, wenn Wissen, Schmied, Material und Arbeit vorhanden sind.

## Architektur

- **Host:** Raylib 5.5, statisch, OpenGL 2.1, Fenster und Darstellung. `host/sim_host.c` liest nur Views, schickt Commands und linkt den Kern direkt. D-71.
- **Simulationskern:** engine-unabhängig, C11 mit C-ABI, deterministische Regeln, Commands, Events, RNG, Weltzustand und Snapshots. Der Host linkt ihn direkt; es gibt keine zweite Regelquelle.
- **Defold:** bleibt als Zwischenstand liegen, ist aber nicht der aktuelle Host. D-34 und D-49 sind durch D-71 ersetzt.
- **Weltmaßstab:** Individuen und Kohorten werden hybrid verarbeitet. Beobachtung darf keine Personen erschaffen.
- **Wissen:** gemeinsamer Siedlungspool ohne persönliche Obergrenze; Wissen allein erzeugt keine Produktionsfähigkeit.
- **Persistenz:** lokale Spielstände zuerst, plattformneutral und offline nutzbar. Cloud-Sync ist optional.
- **Cloud ist nicht die Simulation:** keine Tick- oder NPC-Aufrufe zum Server.

## Desktop-Beleg: Gate 0 und M1

![Gate-0-Fenster](docs/09-planning/bilder/gate0-window.png)

Gate 0 beweist Fenster, Grafik und Kern-Link. M1 zeigt den ersten Spielstand aus dem Kern:

![M1-Endzustand](docs/09-planning/bilder/raylib-m1-end.png)

- `scripts/gen_host_content.py` erzeugt aus `content/` den C-Header und die CLI-Sequenz; `host/sim_host.c` baut dieselbe Welt über `simcore_*` auf. `host/main.c` ist durch den M1-Host ersetzt.
- `host/Makefile` baut gegen `cpp-core/build/libsimcore.a` und die gepinnte `libraylib.a`.
- M1 fährt 144 Ticks, schreibt `docs/09-planning/bilder/raylib-m1-start.png`, `raylib-m1-end.png` und `raylib-m1-run.json`.
- Host und `simcore_cli` liefern denselben Hash: Start `528ecc79…`, Ende `19fdcd86…`. Der Ast steigt von 60 auf 6.060 milli, Beeren von 42.000 auf 87.625 milli; `gameOver` bleibt 0.
- Details: [M1-Beleg](docs/08-validation/raylib-m1-evidence.md).
- Der Kern meldet **304 bestanden, 0 fehlgeschlagen**.
- Der Host ist noch nicht bedienbar; die M1-Sequenz ist fest. Das ist M2.

## Bauen und prüfen

```bash
python scripts/fetch_raylib.py
make -C cpp-core all
make -C host
make -C host run
python scripts/verify_m1.py
```

Auf Windows liegt die Toolchain in `tools/w64devkit` (nicht versioniert); vor dem Bauen `export PATH="$PWD/tools/w64devkit/bin:$PATH"`. Raylib wird einmalig mit `PLATFORM=PLATFORM_DESKTOP RAYLIB_LIBTYPE=STATIC GRAPHICS=GRAPHICS_API_OPENGL_21` gebaut; der Pin steht in `scripts/raylib-pin.json`.

`scripts/preflight.ps1 -Strict` delegiert an `scripts/preflight.py`. Zweimal hintereinander auf sauberem Baum ist das Minimum. Ein Lauf mit WARN ist kein bestandener Lauf.

## Was noch nicht existiert

Es gibt keine bedienbare Spiel-UI im Raylib-Host, keine Kamera-/Maussteuerung, keine SaveStore-Adapter, keinen Android- oder Browser-Build und keine Plattformabnahme. Die M1-Sequenz ist fest und endet nach 144 Ticks. Die Zehn-Tage-Scheibe läuft weiterhin über `preview/server.py` und den echten Kern; das ist eine Spielscheibe über dem C-Kern, kein Engine-Build. Android- und Browser-Unterstützung sind Ziele, keine gemessenen Builds.

Der nächste Schritt ist M2: 480×270-Renderpuffer, ganzzahlige Skalierung und die erste bedienbare UI nach D-67.
