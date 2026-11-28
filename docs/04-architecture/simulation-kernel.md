# Simulationskern

Einzige Phasenliste. Kanon-Reihenfolge: INTAKE, TIME, WORLD, NEEDS, SOCIETY, LABOR, LOGISTICS, PRODUCTION, ECONOMY, SECURITY, KNOWLEDGE, COMMIT

## Zeit

Ein Tick dauert die Minuten aus `content/kernel.json`. Ein Tag hat die dort genannte Tickzahl. Geschwindigkeit 0 ist Pause. 1, 3 und 10 sind Vielfache der dort genannten Ticks pro realer Sekunde. Das Renderziel ist eine andere Zahl und beeinflusst den Hash nicht.

Schlaf ist die dort genannte Stundenzahl in Ticks. Ein Feuer, ein Angriff oder ein Einsturz in diesen Ticks weckt die Person. Sie wird nicht an das Tagesende gesetzt.

## Phasen

| Index | Id | Schreiber |
|---|---|---|
| 0 | INTAKE | jeder Owner nur den eigenen Zustand, Reihenfolge unten |
| 1 | TIME | World |
| 2 | WORLD | World |
| 3 | NEEDS | Population |
| 4 | SOCIETY | Society |
| 5 | LABOR | Labor |
| 6 | LOGISTICS | Logistics |
| 7 | PRODUCTION | Production |
| 8 | ECONOMY | Economy |
| 9 | SECURITY | Security |
| 10 | KNOWLEDGE | Knowledge |
| 11 | COMMIT | Persistence |

| Phase | Tut |
|---|---|
| INTAKE | Wendet liegen gebliebene Commands und die Events des vorigen Ticks an. Auswahl-Commands individualisieren hier. |
| TIME | Kalender, Geschwindigkeitsfaktor ist schon außerhalb angewendet; diese Phase setzt nur die Spieluhr fort. |
| WORLD | Wetter, Verderb, Lagerstätten, Brand. |
| NEEDS | Hunger, Ruhe, Gesundheit der Individuen. Kohorten histogrammweise. |
| SOCIETY | Haushalt, Gruppe, Forderung. Schreibt keine Güter. |
| LABOR | Wählt Arbeit. Liest Verfügbarkeit per Query. Bewegt nichts. |
| LOGISTICS | Reserviert, trägt, schließt Transport ab. |
| PRODUCTION | Verbraucht lokale Inputs, erzeugt Outputs, emittiert Praxis als Command an Knowledge. |
| ECONOMY | Preise, Löhne, Steuern, Münzen. |
| SECURITY | Drohung, Diebstahl, Kampf. |
| KNOWLEDGE | Pools fortschreiben, Tageswurf auf Entdeckung, Experimente beenden. |
| COMMIT | Zählgleichheit prüfen, Hash bilden, Snapshot wenn fällig, Events für den nächsten INTAKE publizieren. Keine Gameplay-Entscheidung. |

Individualisierung passiert in der Phase der Ursache, ausgeführt vom Owner Population in seiner nächsten Schreibscheibe: noch in INTAKE, wenn der Befehl dort liegt, sonst als Command, der Population im nächsten INTAKE erreicht, falls die Ursache nach NEEDS liegt. Population schreibt den Moduswechsel selbst. Andere schicken nur den Command.

## Hash

SHA-256 über die kanonische Bytefolge, Abschnitte in fester Ordnung: Welt, Personen nach Id, Kohorten nach Schlüssel, Haushalte, Lots, Konten, Transporte, Wissen, offene Commands, Gesetze. Ganze Zahlen little-endian int64. Keine Gleitkommazahl. Kamera, FPS und Wanduhr fehlen.

Derselbe Seed, dieselbe Command-Folge, derselbe Hash. Auf zwei Maschinen, weil kein Gleitkomma im Zustand liegt.

## Zufall

`nextU64(stream, index)` sind die ersten acht Bytes von SHA-256 aus Weltseed, Stromname und Index als little-endian uint64. Ströme: `worldgen`, `population`, `knowledge`, `economy`, `logistics`, `security`. Der Index steht im Save. Es gibt keinen globalen Generator.

## Relevanz

Relevanz ändert die Updateklasse, nicht die Existenz.

- gewählt: 1000, Klasse HOT, jeder Tick
- offene Pflicht: 400, alle 6 Ticks
- eine Kante zur gewählten Person: 200
- in der geladenen Siedlung, sonst nichts: 100
- darunter, Individuum: selten, alle 144 Ticks
- Kohorte: ein Schritt alle 144 Ticks für die ganze Kohorte

Auswahl ist ein Command. Die Kamera addiert null.

## Invariante am COMMIT

Zahl der lebenden kompakten Identitäten = Zahl der Individuen + Summe der Kohortenzähler. Ein Verstoß ist ein Block des Ticks im Test und ein Defekt im Spiel, kein stilles Weiterrechnen.
