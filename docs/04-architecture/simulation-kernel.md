# Simulationskern

Einzige Phasenliste als Zielvertrag; der Tickpfad führt heute keinen Zwölf-Phasen-Dispatcher aus. Kanon-Reihenfolge: INTAKE, TIME, WORLD, NEEDS, SOCIETY, LABOR, LOGISTICS, PRODUCTION, ECONOMY, SECURITY, KNOWLEDGE, COMMIT

## Zeit

Ein Tick dauert die Minuten aus `content/kernel.json`. Ein Tag hat die dort genannte Tickzahl. Geschwindigkeit 0 ist Pause. 1 und 3 sind Vielfache der dort genannten Ticks pro realer Sekunde. Das Renderziel ist eine andere Zahl und beeinflusst den Hash nicht.

Die einzige Umrechnung Tick zu Tag ist `world_day_of_tick` in `simcore/src/world_core.c`; keine Regel teilt selbst. Der Vertrag steht in [SSOT-Konstanten](../00-governance/ssot-constants.md).

Schlaf ist die dort genannte Stundenzahl in Ticks. Ein Feuer, ein Angriff oder ein Einsturz in diesen Ticks weckt die Person. Sie wird nicht an das Tagesende gesetzt.

## Tag

Ein Tag hat die Tickzahl aus `content/kernel.json`. Beim Tageswechsel läuft die Tagesregel einmal, in fester Reihenfolge und passend zur Phasenliste: NEEDS vor PRODUCTION.

- NEEDS: Die eine Vorratssite isst eine Tagesration aus `content/kernel.json`; ein zweites Lager wird beim Anlegen und Laden abgewiesen. Reicht der Vorrat nicht, fällt der Bestand auf null und der Tag zählt als Hungertag. Der Bestand wird nie negativ.
- PRODUCTION: Jede Naturstätte erzeugt ihren Tagesertrag aus `content/sites.json`, begrenzt durch die dort genannte Kappe. Der Zuwachs ist nie größer als der freie Platz.

Beides ist ganzzahlig und gehört zum kanonischen Zustand: Hungertage und Ertragsregeln stehen im Save und im Hash. Ertragsregeln dürfen nur gesetzt werden, solange der erste Tick nicht gelaufen ist.

## Bedürfnisse

Jeder Bürger trägt Hunger und Erholung als Zustand von 0 bis 1000. Beide wachsen je Tick aus `content/kernel.json` (`citizenNeeds`). Gerechnet wird mit Quotient und Rest aus der Konfiguration (`world_cache_need_steps`), nicht mit einer Schleife je Bürger und Tick: derselbe Zuwachs, ein Bruchteil der Arbeit. Die beiden Werte sind abgeleitet, stehen weder im Save noch im Hash. Die Handlung folgt aus dem Zustand, nicht aus einem Skript:

- Ab `eatAtHunger` geht der Bürger zur Feuerstelle, isst und kehrt zur Arbeit zurück.
- Unter `restAtRest` ruht er an der Feuerstelle, bis sich die Erholung erholt hat.
- Die Mahlzeit zahlt die Vorratssite. Sie kostet eine Ration, bei vollem Hunger zwei. Reicht der Vorrat nicht, bleibt der Bürger hungrig, arbeitet mit halbem Fortschritt und versucht es nach einer Pause erneut.

Was Bürger zwischen zwei Tageswechseln gegessen haben, zählt gegen die Tagesration; der Tageswechsel verrechnet nur den Rest der Siedlung. Damit ist der Tag nicht doppelt gebucht. Bürger entstehen nur in einem Weltzustand mit konfigurierten Bedürfnissen.

### Arbeit am Ort

Eine Person kann an eine Sammelstätte gebunden sein: `work <Person> <Stätte>` beziehungsweise `SIMCORE_CMD_ASSIGN_WORK`, mitten im Spiel erlaubt. Arbeitsplätze sind Wald, Staude, Stein, Erz und Kohle. Ein Lager, eine Feuerstelle oder eine Werkstatt nimmt keine Arbeit an (`-18`); eine unbekannte Person ergibt `-17`, eine unbekannte Stätte `-8`, Stätte `0` hebt die Bindung auf.

Jeder abgeschlossene Arbeitszyklus trägt eine Ladung von 1000 Milli der Ressource, die die Stätte hergibt — der erste Tagesertrag, sonst der erste Bestand in Indexreihenfolge — von der Stätte ins Lager. Die Buchung geschieht genau einmal: die Ladung verschwindet am Ort und erscheint im Lager, der Bestand wird nie negativ und nie doppelt. Ohne Arbeitsplatz, ohne Lager oder bei leerer Stätte entsteht kein Ertrag; Personen ohne Arbeitsplatz bleiben erlaubt. Die Tagesrations-Regel bleibt davon unberührt, weil sie nur Nahrung bucht: Arbeit ist kein zweites Essen.

Der Arbeitsplatz ist Teil des Personenrekords und überlebt Save und Load. Ein Stand der Version 6 kennt das Feld nicht und lädt mit allen Personen ohne Arbeitsplatz.

### Arbeit mit Werkzeug und Rezept

Eine Person kann an einem Arbeitsplatz nach Rezept arbeiten: `craft <Person> <Rezept>` (`SIMCORE_CMD_ASSIGN_RECIPE`), mitten im Spiel erlaubt. Die Rezepte meldet der Host aus `content/recipes.json` an (`simcore_define_recipe`); die Datei ist ein Index, der Bestand liegt thematisch geteilt in `content/recipes/*.json` und wird beim Laden in Indexreihenfolge zusammengeführt. Sie sind Inhalt und stehen nicht im Save. Der Kern kennt nur Ort, Werkzeug, Material und Ergebnis; neben dem Hauptmaterial trägt ein Rezept bis zu drei weitere Posten (`simcore_add_recipe_input`, CLI `recipe_input`), die gemeinsam geprüft und verbraucht werden.

Zugewiesen wird nur, wenn die Regel erfüllt ist: unbekanntes Rezept `-19`, keine Stätte dieses Typs `-20`, Werkzeug nicht im Lager `-21`, Material fehlt `-6`. Sonst übernimmt die Person das Rezept und, wenn ihr bisheriger Platz nicht passt, die erste Stätte des Rezepttyps. Rezept `0` nimmt das Rezept weg, der Arbeitsplatz bleibt.

Genau ein Lager: Mahlzeit, Arbeitsertrag und Rezept buchen in das eine Vorratszelt (`settlement_store`). Ein zweites Vorratszelt weist `create_site` mit `-23` ab, statt es still unerreichbar neben das erste zu stellen; der Stand bleibt dabei unberührt. Mehrere Lager sind Aufgabe der Transportphase, nicht dieses Kerns.

Jeder abgeschlossene Arbeitszyklus läuft dann als Rezept: Werkzeug und Material kommen aus dem Lager, das Ergebnis geht ins Lager — statt der Rohstoffladung, nicht zusätzlich. Fehlt das Werkzeug später oder das Material, bucht der Zyklus nichts; es gibt keinen Rückfall auf den Rohstoff. Das Rezept ist Simulationszustand: es steht im Personenrekord, im Hash und im Save.

### Auswahl einer Person

`select <Person>` (`SIMCORE_CMD_SELECT`) klappt genau eine Person für die Anzeige auf; `0` hebt auf, eine unbekannte Person ergibt `-17` und lässt die alte Auswahl stehen. Die Auswahl ist Anzeigezustand: sie steht nicht im Save, nicht im Hash und beeinflusst keinen Tick. Sonst würde ein Klick den Weltzustand verschieben und zwei Läufe wären nicht mehr vergleichbar. Nach dem Laden ist deshalb niemand ausgewählt.

Touch und Maus schicken denselben Command. Die Seite trifft die Figur auf der Karte, schickt die Kennung und zeigt, was in der Zustandsausgabe steht: Person, Arbeitsplatz, Zyklen, Hunger, Erholung und Handlung. Ein zweiter Griff auf dieselbe Person hebt die Auswahl auf; leerer Boden bleibt den alten Klickwegen vorbehalten (Staude ernten, Bauen setzen).

Der Kern hält 192 Personen (`SIMCORE_MAX_CITIZENS`). Das ist die größere der beiden Mengen — der in [Start](../02-gameplay/start-slice.md) geforderte Prüfbestand von 150 — plus Reserve für Geburten; die fünf Startpersonen und der Prüfbestand stehen nie zugleich in einer Welt. Die Kapazität ist eine Konstante, kein Content-Wert; sie wächst nur mit einem Beleg. Der Prüfbestand läuft in `cpp-core/tests/test_population.c` mit denselben Regeln: zwei Tage, gleiche Kennungen, gleicher Hash nach Save und Load.

## Karte und Darstellung

Die Geländefelder liegen im Kern (`simcore_get_field_terrain`, `simcore_get_terrain_digest` in `simcore/include/simcore.h`); `generateLook` in `preview/lib/world-look.js` hat keinen Aufrufer und ist kein Teil der Anzeige. Der Kern kennt keine Kacheln. Die Stätten aus dem Kern bekommen Plätze auf der Karte, die blockieren; Bürger laufen mit A* um sie herum. Gelände, Streuung und Stätten werden einmal gebacken, Figuren und Licht je Bild gezeichnet.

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

## Geschosse

Ein Pfeil ist Weltzustand, nicht Anzeige. `SIMCORE_CMD_FIRE` (im Spiel `fire <Schütze> <Ziel> [Tempo]`) legt ein Geschoss an: Ausgangsstätte, Zielstätte, Position, Richtung je Tick, Steiggeschwindigkeit und Flugdauer. Danach gehört es dem Tick: `world_step_projectiles` bewegt jedes Geschoss nach den Bürgern und vor der Tagesregel, prüft zuerst den Boden und dann die Ankunft und nimmt es aus der Welt, sobald es angekommen ist — als Treffer, als Aufschlag oder als Fehlschlag.

Gerechnet wird ausschließlich in Festkomma-Kacheln (`simcore_fixed_t`, 1e6 je Kachel): waagerecht gleichmäßig mit `PROJECTILE_SPEED`, senkrecht mit der Schwerkraft `PROJECTILE_GRAVITY` je Tick. Die Steiggeschwindigkeit wird beim Abschuss aus der Ballistik gelöst (`h0 + n*v - g*n*(n-1)/2 = Zielhöhe`), die Entfernung über eine ganzzahlige Wurzel. Mehr als `PROJECTILE_LIFT_MAX` hebt der Bogen nicht; dann fliegt der Pfeil zu flach und kommt vor dem Ziel herunter. Die Reichweite ist damit keine zweite Regel, sondern folgt aus Tempo, Schwerkraft und Bogenkraft.

Ein Schuss ändert den Hash. Welten ohne Schuss bleiben unverändert: der Geschossblock (Zahl der Geschosse, Bilanz, zuletzt getroffene Stätte, je Geschoss 40 Byte) steht optional hinter dem Weltblock und fehlt, solange nie geschossen wurde. Save-Version ist 15 (`SAVE_VERSION` in `simcore/src/world_save_internal.h`); der Geschossblock bleibt optional, die Feldkarte ist Pflicht. Ein Save ohne Block lädt wie bisher, ein Save mit Block wird größen­geprüft und danach geladen. Abgeleitet ist nichts davon — Position und Flug gehören zum Zustand, sonst wäre ein Schuss nicht reproduzierbar.

Höchstens `SIMCORE_MAX_PROJECTILES` (acht) Geschosse gleichzeitig; das nächste wird mit `SIMCORE_ERR_PROJECTILE_LIMIT` abgewiesen, ohne den Zustand anzufassen. Die Anzeige liest Position und Höhe über `simcore_get_projectile` und zeichnet daraus die Bahn.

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
