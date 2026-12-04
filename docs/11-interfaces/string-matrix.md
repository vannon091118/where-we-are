# String-Matrix

Deutsch ist die Quellsprache. Status der Zeilen: `QUELLE`. Das ist kein Entscheidungsstatus.

Die Matrix ist die Prozesssicht auf die Quelle. Jede Zeile muss in
`content/strings.json` stehen, jeder Eintrag der Quelle muss hier stehen. Der
Text wird zeichengleich verglichen; `python scripts/style_check.py` blockiert
eine fehlende, zusätzliche oder abweichende Zeile.

| String-ID | Kontext | Deutsch | Platzhalter | Typen | Status |
|---|---|---|---|---|---|
| `ui.main.new_game` | Hauptmenü | Neues Leben | — | — | QUELLE |
| `ui.main.load_game` | Hauptmenü | Laden | — | — | QUELLE |
| `ui.main.options` | Hauptmenü | Optionen | — | — | QUELLE |
| `ui.sim.pause` | Simulation | Pause | — | — | QUELLE |
| `ui.sim.speed` | Simulation | Geschwindigkeit: {speed}× | {speed} | speed: int, einer von kernel.json speeds [0, 1, 3]; Semantik siehe speedSemantics | QUELLE |
| `ui.population.selected` | Bevölkerung | Ausgewählt: {name} | {name} | name: string, person display name | QUELLE |
| `ui.knowledge.discovery` | Wissen | Neue Erkenntnis: {discovery} | {discovery} | discovery: string, discovery display | QUELLE |
| `ui.knowledge.blocked` | Wissen | Herstellung blockiert: {missing} | {missing} | missing: string | QUELLE |
| `ui.logistics.delivery` | Logistik | Lieferung eingetroffen: {amount} {resource} | {amount}, {resource} | amount: int; resource: string, resource display | QUELLE |
| `ui.social.petition` | Gesellschaft | Eine Gruppe fordert: {demand} | {demand} | demand: string | QUELLE |
| `ui.security.threat` | Sicherheit | Bedrohung erkannt: {threat} | {threat} | threat: string | QUELLE |
| `ui.hud.day` | Spiel-HUD | Tag {day} | {day} | day: int, Tagesnummer seit Spielstart | QUELLE |
| `ui.hud.store` | Spiel-HUD | Lager {amount} | {amount} | amount: int | QUELLE |
| `ui.hud.hunger` | Spiel-HUD | Hunger {level} | {level} | level: int, Stufe des Hungers | QUELLE |
| `ui.hud.citizens` | Spiel-HUD | {count} Bürger | {count} | count: int, Anzahl Personen | QUELLE |
| `ui.hud.work` | Spiel-HUD | Arbeit | — | — | QUELLE |
| `ui.hud.build` | Spiel-HUD | Bauen | — | — | QUELLE |
| `ui.hud.map` | Spiel-HUD | Weltkarte | — | — | QUELLE |
| `ui.hud.pause` | Spiel-HUD | Zeit anhalten | — | — | QUELLE |
| `ui.hud.resume` | Spiel-HUD | Weiter | — | — | QUELLE |
| `ui.hud.step` | Spiel-HUD | Schritt | — | — | QUELLE |
| `ui.hud.day_step` | Spiel-HUD | Tag | — | — | QUELLE |
| `ui.hud.zoom` | Spiel-HUD | Sicht {zoom} % | {zoom} | zoom: int, Prozent der Sichtstufe | QUELLE |
| `ui.hud.selected` | Spiel-HUD | Stätte: {name} | {name} | name: string, person display name | QUELLE |
| `ui.hud.none` | Spiel-HUD | keine Stätte | — | — | QUELLE |
| `ui.site.store_tent` | Stätte | Lagerzelt | — | — | QUELLE |
| `ui.site.tree` | Stätte | Baum | — | — | QUELLE |
| `ui.site.stone_scatter` | Stätte | Stein | — | — | QUELLE |
| `ui.site.bush` | Stätte | Staude | — | — | QUELLE |
| `ui.site.ore_node` | Stätte | Erz | — | — | QUELLE |
| `ui.site.coal_node` | Stätte | Kohle | — | — | QUELLE |
| `ui.site.clear_ground` | Stätte | Boden | — | — | QUELLE |
| `ui.site.firepit` | Stätte | Feuerstelle | — | — | QUELLE |
| `ui.site.field` | Stätte | Feld | — | — | QUELLE |

Platzhalter stehen in geschweiften Klammern und sind in `content/strings.json` typisiert. Ein Platzhalter ohne Typ und ohne Verwendung ist keiner. Die Simulation speichert Ids, keine Sätze.

Der Menüeintrag heißt „Neues Leben“. Ein anderer Titel ist ein Widerspruch zu D-28.
