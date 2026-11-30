# Browser-Gate: Raylib 5.5 als WebAssembly

Stand 30.11.2026. Dieses Dokument beantwortet eine Frage: Was kostet ein
Browser-Build, bevor Browser als Produkt geplant wird? Es ist kein Beleg. Es
gibt heute keinen WASM-Build, keine Browser-Abnahme und keinen CI-Job dafür.

## Kurzfassung

- **Technisch machbar.** Raylib 5.5 hat `PLATFORM_WEB`; der Standard ist
  OpenGL ES 2.0 und wird von Emscripten nach WebGL 1 übersetzt. WebGL 2 ist
  optional über `GRAPHICS_API_OPENGL_ES3` plus `-s MAX_WEBGL_VERSION=2`.
- **WebGL 2 ist keine Voraussetzung.** Unser Host braucht nur den
  ES2-Funktionsumfang: 2D-Sprites, Texturen, Point-Filter, Blending.
- **Der Host ist klein genug.** 480×270-Renderpuffer, Atlas 512×462, 40 Chunks
  à 256×256 Texel (rund 10,5 MB RGBA), keine Threads im Kern.
- **Der Aufwand liegt nicht im Rendern.** Er liegt in Build-Ziel, Main-Loop,
  Asset-Paket, Eingabe, Canvas und Save.
- **SaveStore ist Desktop, nicht Browser.** Der Desktop-Adapter aus Phase 6
  ist belegt; IDBFS ist ein Dateisystem, kein Ersatz für einen eigenen
  Browser-SaveStore.

## Was Raylib 5.5 liefert

| Baustein | Stand |
|---|---|
| Backend | `PLATFORM_WEB` mit GLFW3 über Emscripten |
| Grafik | ES 2.0 → WebGL 1 als Standard; ES 3.0 → WebGL 2 optional |
| Zweites Backend | `PLATFORM_WEB_RGFW`, neu in 5.5 |
| Main-Loop | `emscripten_set_main_loop` statt blockierender `while`-Schleife |
| Dateien | virtuelles Dateisystem; Assets über `--preload-file` als `.data` |
| Audio | WebAudio über Emscripten; in M5 nicht benötigt |
| Threads | nicht nötig; Threads würden COOP/COEP und SharedArrayBuffer verlangen |

Quellen: [Raylib-Wiki „Working for Web"](https://github.com/raysan5/raylib/wiki/Working-for-Web-(HTML5)),
[Emscripten OpenGL-Support](https://emscripten.org/docs/porting/multimedia_and_graphics/OpenGL-support.html).

## Was unser Host konkret braucht

1. **Eigenes Build-Ziel.** Raylib mit `PLATFORM=PLATFORM_WEB` über `emcc` bauen;
   den Host mit `emcc` linken. Die Desktop-Bibliotheken (`-lopengl32`, `-lgdi32`,
   `-lwinmm`) entfallen; `-s USE_GLFW=3` und `-s ASYNCIFY` kommen hinzu.
2. **Loop umbauen.** `host_run_world_live()` in `host/world_demo.c` nutzt eine
   blockierende Schleife. Im Browser wird daraus ein Callback pro Frame. Die
   Sequenz- und Belegmodi bleiben Desktop.
3. **Assets paketieren.** `build/assets/atlas.bin` und `atlas.png` müssen unter
   demselben relativen Pfad im virtuellen Dateisystem liegen. Fehlt eine Datei,
   scheitert Raylib still und das Canvas bleibt schwarz.
4. **Eingabe und Canvas.** Mausrad, WASD/Pfeile und Klick funktionieren über
   GLFW3; Canvas-Fokus, Kontextmenü und Größenänderung brauchen eigene Behandlung.
   `SetWindowMinSize` und das Festsetzen der Fenstergröße entfallen.
5. **Determinismus.** Der Kern bleibt derselbe; der Hash ist ganzzahlig. Solange
   keine Threads und keine Gleitkommazahlen in den kanonischen Zustand gelangen,
   ist WebAssembly für denselben Command-Strom deterministisch.
6. **Speichern.** Erst nach dem Browser-SaveStore (Desktop-Adapter steht). Dann IDBFS mit
   `FS.syncfs`, nicht `localStorage`. Ein Save-Roundtrip ist Teil des Gates.
7. **Kein Audio, kein Multiplayer, kein Server-Tick.** Alles davon ist nicht
   Browser-Gate, sondern ein eigenes Feature.

## Aufwand (Schätzung, keine Messung)

| Paket | Inhalt | Personentage |
|---|---|---|
| W0 | Spike: Raylib als WASM, Fenster, ein Frame | 1–2 |
| W1 | Host-Build-Ziel, Loop, Desktop/Web trennen | 2–3 |
| W2 | Asset-Paket, Pfade, Atlas und Chunks laden | 1 |
| W3 | Eingabe, Canvas, Letterbox, Fokus | 2–3 |
| W4 | Hash-Parität gegen `simcore_cli`, Wiederholung | 1–2 |
| W5 | Save über IDBFS (setzt Phase 6 voraus) | 3–5 |
| W6 | Zwei Browser, Safari-Lauf, Ladezeit, Größe | 2–3 |

Summe ohne Save: **7–11 Personentage**. Mit Save: **10–16 Personentage**.
Das ist eine Schätzung für einen Entwickler mit KI-Unterstützung, keine Zusage.
Sie enthält keine Portierung von Touch oder Mobile.

## Abnahmekriterien für das Gate

1. Der Build entsteht reproduzierbar aus dem gepinnten Raylib und einer
   festgeschriebenen Emscripten-Version.
2. Das Canvas zeigt 480×270-Inhalt, ganzzahlig 2×/4× skaliert, Point-Filter,
   Letterbox.
3. Maus, Mausrad und Tastatur erzeugen dieselben Commands wie der Desktop-Host.
4. Derselbe Command-Strom ergibt nach N Ticks denselben Hash wie `simcore_cli`.
5. Ladezeit, WASM-Größe und Speicherbedarf sind protokolliert, nicht behauptet.
6. Ein Save-Roundtrip funktioniert, sobald der Browser-SaveStore existiert.
7. Der Build braucht keine Threads und keine COOP/COEP-Header.
8. Zwei Browser sind geprüft, darunter ein Safari-Lauf.

## Risiken

- **ASYNCIFY** vergrößert das Modul und kostet Performance; ohne es braucht der
  Loop einen echten Umbau.
- **`ALLOW_MEMORY_GROWTH`** ist laut Raylib-Wiki nicht empfohlen; ein festes
  Budget (etwa 64 MB) muss gegen Chunks und Atlas gemessen werden.
- **Asset-Pfade** sind die häufigste Fehlerquelle: ein fehlendes Preload ergibt
  ein schwarzes Canvas ohne Meldung.
- **Safari** und WebGL-1-Grenzen sind ein eigener Prüfpunkt; ES3/WebGL 2 darf
  keine stille Voraussetzung werden.
- **Save** ist ohne Browser-Adapter nicht ehrlich prüfbar; ein Browser-Save
  vor dem Browser-SaveStore wäre ein zweiter Speicherpfad.
- **Kein CI-Beleg:** Es gibt heute keinen Browser-Job; das Gate braucht einen
  eigenen, reproduzierbaren Lauf.

## Entscheidung

Browser bleibt ein eigenes Gate und ist kein Produktpfad, bis die acht
Abnahmekriterien belegt sind. M5.3 ist live PASS; M6 liefert Wege, Agenten,
Transport und LOD, aber keinen Browser-Build. Die offene Dachkonstruktion hat
Vorrang; der Desktop-SaveStore ist belegt. WebGL 2 wird nur gewählt, wenn ein
konkreter Grund es verlangt; WebGL 1 genügt für den geplanten 2D-Host.
