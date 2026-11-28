# String-Matrix

Deutsch ist die Quellsprache. Status der Zeilen: `QUELLE`. Das ist kein Entscheidungsstatus.

| String-ID | Kontext | Deutsch | Platzhalter | Typen | Status |
|---|---|---|---|---|---|
| `ui.main.new_game` | Hauptmenü | Neues Leben | keine | — | QUELLE |
| `ui.main.load_game` | Hauptmenü | Laden | keine | — | QUELLE |
| `ui.main.options` | Hauptmenü | Optionen | keine | — | QUELLE |
| `ui.sim.pause` | Simulation | Pause | keine | — | QUELLE |
| `ui.sim.speed` | Simulation | Geschwindigkeit: {speed}× | `{speed}` | int, one of 0, 1, 3, 10 | QUELLE |
| `ui.population.selected` | Bevölkerung | Ausgewählt: {name} | `{name}` | string, person display name | QUELLE |
| `ui.knowledge.discovery` | Wissen | Neue Erkenntnis: {discovery} | `{discovery}` | string, discovery display | QUELLE |
| `ui.knowledge.blocked` | Wissen | Herstellung blockiert: {missing} | `{missing}` | string | QUELLE |
| `ui.logistics.delivery` | Logistik | Lieferung eingetroffen: {amount} {resource} | `{amount}`, `{resource}` | int, string, resource display | QUELLE |
| `ui.social.petition` | Gesellschaft | Eine Gruppe fordert: {demand} | `{demand}` | string | QUELLE |
| `ui.security.threat` | Sicherheit | Bedrohung erkannt: {threat} | `{threat}` | string | QUELLE |

Platzhalter stehen in geschweiften Klammern und sind in `content/strings.json` typisiert. Ein Platzhalter ohne Typ und ohne Verwendung ist keiner. Die Simulation speichert Ids, keine Sätze.

Der Menüeintrag heißt „Neues Leben“. Ein anderer Titel ist ein Widerspruch zu D-28.

Die alte Zeile, eine Person werde genauer beobachtet, ist gestrichen. Auswahl ist ein Befehl und der Text sagt das.
