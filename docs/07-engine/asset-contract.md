# Assetvertrag

Quelle sind JSON-Zeichnungen und eine globale Palette. Laufzeit ist ein
Build-Artefakt: eine Atlastextur, ein Binärindex und ein Manifest. Der Host
liest zur Laufzeit kein JSON und löst keine Palette auf.

## Globale Palette

`assets/atlas/base-palette.json` ist die einzige Farbtabelle. Schlüssel sind
`1`–`9` und `a`–`v`, `.` ist transparent. Eine Zeichnung nennt nur Indizes,
niemals Hex-Werte. Schlüssel werden angehängt, nie umgedeutet; eine neue Farbe
bekommt einen neuen Schlüssel.

`assets/palettes/base-palette.json` ist eine Kompatibilitätskopie für den
Preview-Prüfpfad. Beide Dateien müssen dieselbe Tabelle enthalten; der Preflight
vergleicht sie. Eine dritte Palette gibt es nicht.

## Zeichnungsschema

Pflichtfelder je Zeichnung:

- `id` eindeutig, `schemaVersion` ganzzahlig (aktuell 1)
- `width`, `height` ganzzahlig und positiv
- `palette` mit dem Wert `base`
- `anchor` als Pixelpunkt innerhalb der Fläche. Figuren und größere Objekte nutzen den Fußpunkt; transparente Feld-Overlays nutzen den Zellursprung `0,0`.
- `frames[]` mit `durationMs` > 0 und `pixels`

Jede Pixelzeile hat genau `width` Zeichen, jede Zeichnung genau `height` Zeilen.
Ein unbekanntes Zeichen, eine fehlende Palette oder ein Frame ohne Dauer ist ein
Buildfehler. Es gibt keinen stillen Platzhalter und kein Magenta.

Animationen bleiben im Raster. Knochen oder freie Transformationen kommen erst
mit einem eigenen Vertrag. Höchstens 16 Frames je Zeichnung.

## Build-Artefakt

`scripts/build_asset_atlas.py` liest alle Zeichnungen aus `assets/atlas/` und
`assets/drawings/`, prüft das Schema und schreibt:

- `build/assets/atlas.png` — RGBA, Farben bereits aufgelöst, transparente Pixel
  mit Alpha 0
- `build/assets/atlas.bin` — fester Index für den C-Loader
- `build/assets/manifest.json` — lesbare Beschreibung für Prüfung und Werkzeuge

Der Index hat einen Kopf `WWAT`, Version 1 und einen Datensatz je Zeichnung:
Kennung, Rect im Atlas, Frame-Breite und -Höhe, Frame-Zahl, Anker und bis zu 16
Frame-Dauern. Die Reihenfolge ist die Reihenfolge der Zeichnungen; der Loader
sucht über die Kennung.

Frames einer Zeichnung liegen nebeneinander. Fußpunktorientierte Figuren und
Objekte werden über die Foot-Draw-Funktionen an ihrem Anker gesetzt. Feld-
Overlays mit Anker `0,0` werden am linken oberen Zellursprung gezeichnet. Die
Atlastextur wird einmal geladen und mit `TEXTURE_FILTER_POINT` gesetzt. Es gibt
keine Allokation je Bild.

## Dynamische Feld-Overlays

Statische Geländevarianten werden beim Chunk-/Canvas-Bake ausgewählt und
bleiben danach unverändert. `water-shallow` und `water-deep` behalten ihre
mehreren Quellframes; `grass-wind` und `water-glint` sind transparente,
vierbildrige 16×16-Overlays. Sie werden nur für sichtbare Felder pro Frame
gezeichnet und nicht in die statischen Chunks eingebrannt.

Browser und Raylib verwenden denselben Koordinatenhash (32-Bit-Mix mit
denselben Konstanten und Salts). Das hält Variantenwahl und Animationsphasen
zwischen beiden Renderern reproduzierbar. Die Browser-Szene ruft
`drawAnimatedTerrain` nach dem statischen Canvas-Bake auf; die native
Weltansicht ruft `host_world_chunks_draw_animated` nach dem Chunk-Pass auf.
Beide lesen dieselben Atlas-IDs. Raylib nutzt dafür weiterhin die einmal
geladene Atlastextur; es wird keine Textur je Tile erzeugt.

## Validierung

Der Build prüft Maße, Zeilenbreite, Palette, Anker, Frame-Dauer und die
Abdeckung der Site-Regeln. Eine Zeichnung ohne gültigen Frame blockiert den
Build. Der Preflight prüft zusätzlich, dass jede Site-Regel ihre Zeichnung hat
und dass die Figurenanimationen vorhanden und in der Darstellung verdrahtet
sind. Ein Vorkommen der Kennung als Zeichenkette allein ist kein Beleg für eine
Zeichnung; der Host muss den Assetpfad wirklich benutzen.

## Schrift

Die UI benutzt eine Pixel-Schrift mit deutschen Umlauten. Bis eine projekt-
eigene Schrift entschieden ist, zeichnet der Host die Grundbuchstaben der
Raylib-Standardschrift und setzt Ä/Ö/Ü/ä/ö/ü als zwei Punkte darüber; ß wird als
eigenes Zeichen geführt. Die Schrift wird mit Point-Filter und im
Bildschirmraum gezeichnet. Spieltexte stehen in `content/strings.json`, nicht
als Literale im Host.


## Visueller Vertrag

Die visuelle Zielrichtung ist verbindlich in [visual-style-contract.md](../01-vision/visual-style-contract.md) festgelegt. Dieser Assetvertrag bleibt die technische Quelle für das vorhandene JSON-/Palette-/Atlasformat.

Daraus folgen für das bestehende Schema: 90°-Draufsicht, offene Räume ohne Dächer, klare Silhouetten, natürliche Materialmuster, warmer Konturton und lesbare Anker. Assets behalten ihre Funktion über alle Zoomstufen. LOD darf Animationen und Details reduzieren, aber keine Weltidentität oder Objektfunktion verändern.

Es gibt keine neue Grafikpipeline. JSON-Zeichnungen, base-Palette, Atlas-PNG, Binärindex, Manifest, Point-Filter und vorhandene Raylib-Render-Pässe bleiben unverändert. Comic-Stimmung und Wetter werden mit den bestehenden Zeichnungen, Farb-Tints, Alpha-Overlays und Frames erzielt; ein neues Shader- oder Animationsformat ist nicht Teil dieser Art Direction.
