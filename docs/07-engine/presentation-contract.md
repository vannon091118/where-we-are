# Darstellungsvertrag

Verbindlich für Host, Preview und jede spätere Plattform. Der Vertrag legt
Räume, Ebenen und Eigentum fest; er erfindet keine Simsregel. Grundlage sind
D-71 und D-76.

## Koordinatenräume

Es gibt genau vier Räume. Jede Umrechnung nennt Quelle und Ziel; niemand rechnet
frei in einer Szene.

| Raum | Einheit | Definition |
|---|---|---|
| Feld | 1 Feld | 32 Weltpunkte, 128 × 80 Felder je Region |
| Weltpunkt | 1 Punkt | kleinste Welteinheit; Kamera und Figuren rechnen darin |
| Virtueller Pixel | 1 vpx | 480 × 270 Puffer; bei 100 % sind 2 Weltpunkte = 1 vpx |
| Bildschirmpixel | 1 spx | Fenster; ganzzahliges Vielfaches des virtuellen Pixels |

Bei 100 % bedeckt ein Feld 16 × 16 virtuelle Pixel. Ein Bild der Region ist
4096 × 2560 Weltpunkte groß. Die Präsentation skaliert nur ganzzahlig: 2× ergibt
960 × 540, 4× ergibt 1920 × 1080. 1280 × 720 ist 2× mit Letterbox 160/90. Ein
nicht ganzzahliger Maßstab ist ein Fehler, kein Zwischenschritt.

Die Sichtleiter ist relativ zu 480 × 270 definiert:

| Sicht | Weltpunkte je vpx | sichtbarer Ausschnitt |
|---|---|---|
| 20 % | 10,00 | 4800 × 2700, ganze Region mit Rand |
| 45 % | 4,44 | 2133 × 1200 |
| 60 % | 3,33 | 1600 × 900 |
| 100 % | 2,00 | 960 × 540 |
| 200 % | 1,00 | 480 × 270 |
| 450 % | 0,44 | 213 × 120 |

Die Kamera ist Anzeigezustand. Sie geht nicht in den Hash und nicht in den Save.
Ihre Position wird in Weltpunkten gehalten; gezeichnet wird auf ganze virtuelle
Pixel gerundet.

## Filter und Pixel

- Point-Filter für jede Welttextur, jede Figur und jede Kachel. Kein
  Weichzeichnen bei irgendeiner Sichtstufe. Die frühere Regel „weiter als 100 %
  weich“ ist mit D-76 ersetzt.
- Keine gedrehten oder gescherten Pixelgrafiken. Kanten werden als eigene
  Zeichnung gedreht, nicht als Bild.
- Text ist kein Weltsprite. Er wird im Bildschirmraum gezeichnet und skaliert
  mit dem ganzzahligen Präsentationsfaktor.

## Ebenen und Reihenfolge

Von hinten nach vorn:

1. Geländebake, chunkweise (512 × 512 Weltpunkte je Chunk).
2. Böden von Räumen und Wegen (Räume bleiben offen; es gibt keinen Dach-Pass).
3. Stätten und Streuung, nach Fußpunkt sortiert.
4. Schatten der Figuren und Stätten, aus derselben Zeichnung getönt.
5. Figuren, nach Fußpunkt sortiert; Frame aus der Kernhandlung.
6. Geschosse aus Kernpositionen, zwischen zwei Ständen interpoliert.
7. Tageslicht und Feuerlicht als Bildschirm- oder Pufferschicht.
8. UI im Bildschirmraum, außerhalb jeder Weltkamera.

Ein Chunk wird einmal aus dem Kern-Gelände gebacken. Sichtbare Chunks werden je
Bild gezeichnet; unsichtbare kosten nichts. Die Bake-Grenze ist eine
Darstellungsentscheidung, keine Weltregel.


## Offene Räume, Wetter und LOD

Räume werden in jeder Sichtstufe als offene Grundrisse gezeichnet. Ein Dach-Pass ist nicht vorgesehen; die frühere Dachüberlagerung der Preview ist kein Ziel für den Raylib-Host. Boden, Wandkanten, Tür, Einrichtung und Bewohner bleiben aus 90°-Draufsicht lesbar.

Wetterdarstellung verwendet vorhandene Render-Pässe: ein Welt-Tint oder ein einfaches Overlay kann die Welt abdunkeln und abkühlen; Wasser-/Bodenvarianten und bestehende transparente Overlays ergänzen den Zustand. Das Wetter-Overlay liegt unter der UI. Es darf nicht durch zu starke Abdunklung Figuren, Routen, Transporte oder Interaktionspunkte unlesbar machen. Ein neuer Shader ist keine Voraussetzung.

LOD gehört ausschließlich zur Präsentation. Es verändert Spritedetail, Animationsfrequenz, Schatten und gegebenenfalls das visuelle Zusammenfassen von Figuren oder Transportströmen. Identitäten, Positionen, Routen, Ladung, Objektbelegung und kanonische Zustände bleiben unangetastet. Beim Heranzoomen werden dieselben Entitäten aus denselben Kern-Views wieder einzeln dargestellt.

Die Welt nutzt eine helle naturalistische Comic-Pixeloptik mit klaren Konturen und warmen Materialfarben. Die verbindliche Stilbeschreibung und Agenten-Abnahme steht in [visual-style-contract.md](../01-vision/visual-style-contract.md).

## Renderdaten

Der Kern liefert je Bild: Geländekarte mit Version und Digest, Stätten mit
Kennung, Typ und Feldposition, Räume mit Feld und Maßen, Bürger mit Kennung,
Handlung, Hunger und Erholung, Geschosse mit Position und Höhe. Der Host liest
diese Werte und schreibt keinen Simulationszustand.

Figurenpositionen dürfen im Host als Anzeigezustand entstehen, solange sie keine
Spielwirkung haben. Sobald Transport, Kampf oder Erreichbarkeit davon abhängen,
gehört die Position in den Kern. Das bestehende Muster ist
`simcore_projectile_t`: Position im Kern, Interpolation im Host.

## UI

Die Welt wird in den 480 × 270-Puffer gezeichnet. Die UI folgt danach im
Bildschirmraum; eine UI-Einheit ist `layout.scale` Bildschirmpixel. Damit bleibt
Text bei 2× und 4× lesbar, ohne die Weltpixel zu verwaschen.

Die M3-Schale mit Hash, Tick und ASCII-Umlauten ist eine Entwicklungshilfe. Sie
ist nicht die Spiel-UI. Spieltexte kommen aus `content/strings.json`; die
sichtbare Sprache ist Deutsch mit Umlauten.

## Beleg

Jeder Darstellungs-Slice endet mit einem PNG aus dem echten Host und einer
`run.json` mit Seed, Ticks, Hash, Sicht, Kamera und Fenstergröße. Die Kamera
ändert den Hash nicht. Ein Bild ohne Host-Lauf ist kein Beleg.
