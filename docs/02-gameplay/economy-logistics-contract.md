# Wirtschaft und Logistik

Globaler Bestand ist eine Summe, kein Lagerraum. Ein Auftrag reserviert ein Lot an einem Ort oder fordert Transport an. Erst das Event `TransportDelivered` macht das Lot am Ziel `AVAILABLE`.

## Kette

Ressource liegt bei Logistics. Logistics bewegt sie. Production verbraucht nur lokale `AVAILABLE`-Lots und gibt neue Lots an Logistics zurück. Economy handelt mit dem, was irgendwo liegt, und bezahlt über Konten. Knowledge bekommt Praxiseinheiten aus der Arbeit, nicht die Güter.

## Zustände eines Lots

`AVAILABLE`, `RESERVED`, `IN_TRANSIT`, `LOST`, `PLUNDERED`, `DAMAGED`, `CONSUMED`.

`DELIVERED` und `RETURNED` sind Events. Nach Lieferung ist das Lot am Ziel `AVAILABLE`. `DAMAGED` bleibt benutzbar, mit gemerkter Qualitätseinbuße. `LOST` und `PLUNDERED` sind terminal für den bisherigen Eigentümer; Plünderung erzeugt ein neues Lot am Ort des Nehmers, gleicher Menge, neue Id, Ursache im Event.

## Transportauftrag

`NEED`, `PLANNED`, `ASSIGNED`, `TRAVELING`, `FAILED`. Dazu das Event `TransportDelivered`.

Zuordnung: `PLANNED` und `ASSIGNED` halten das Lot `RESERVED`. `TRAVELING` hält es `IN_TRANSIT`. `FAILED` legt es am letzten bekannten Ort als `AVAILABLE`, `LOST`, `PLUNDERED` oder `DAMAGED` ab, je nach Grund im Payload.

## Geld

Jede Mark ist ein `coin`-Lot und eine Buchung. Summe der Konten gleich Summe der Münz-Lots. Quellen und Senken sind nur: Startbestand, Lohn, Steuer, Gebühr, Diebstahl als Umbuchung. Die Oberfläche druckt kein Geld.

## Bootstrap

Ohne Axt gibt es Äste, keinen Stamm. Die Axt braucht keine Schmiede. Stämme brauchen die Axt. Erz braucht die Spitzhacke. Eisen braucht Feuerstelle, Amboss, Erz und Kohle. Der Pflug braucht die Erkenntnis `plow`, die Schmiede, Schmiedekunst mindestens 40 und die Inputs des Rezepts. Er liegt nicht daneben, weil die Felder fleißig waren.

## Rezepte

| Rezept | Start | Erkenntnis | Ticks | Werkzeug | Ort | Mindestskill | Eingang | Ausgang |
|---|---|---|---|---|---|---|---|---|
| `hand_gather_branch` | ja | — | 12 | — | tree | — | — | branch×1 |
| `hand_gather_stone` | ja | — | 12 | — | stone_scatter | — | — | stone×1 |
| `hand_gather_flint` | ja | — | 12 | — | stone_scatter | — | — | flint×1 |
| `hand_gather_berry` | ja | — | 6 | — | bush | — | — | berry×2 |
| `hand_gather_fiber` | ja | — | 8 | — | bush | — | — | fiber×1 |
| `stone_axe` | ja | — | 18 | — | clear_ground | — | branch×1, stone×1, flint×1 | stone_axe×1 |
| `stone_pick` | ja | — | 24 | — | clear_ground | — | branch×1, stone×2, flint×1 | stone_pick×1 |
| `hoe` | ja | — | 16 | — | clear_ground | — | branch×1, stone×1 | hoe×1 |
| `anvil` | ja | — | 20 | — | clear_ground | — | stone×4, branch×1 | anvil×1 |
| `chop_log` | ja | — | 24 | stone_axe | tree | — | — | wood_log×1 |
| `charcoal` | ja | — | 24 | — | firepit | — | wood_log×2 | charcoal×1 |
| `mine_ore` | ja | — | 36 | stone_pick | ore_node | — | — | iron_ore×1 |
| `iron_bar` | ja | — | 36 | — | forge | smithing≥20 | iron_ore×2, charcoal×1 | iron_bar×1 |
| `plow` | nein | plow | 60 | — | forge | smithing≥40 | wood_log×2, iron_bar×1, charcoal×1 | plow×1 |
| `mine_coal` | ja | — | 36 | stone_pick | coal_node | — | — | coal×1 |
| `irrigation_ditch` | nein | irrigation | 80 | hoe | field | farming≥20 | wood_log×2, stone×6 |  |
| `crop_rotation` | nein | crop_rotation | 24 | hoe | field | farming≥30 | grain×4 |  |
| `timbered_shaft` | nein | timbered_shaft | 96 | — | ore_node | — | wood_log×6 |  |
| `coal_sorting` | nein | coal_sorting | 24 | — | forge | — | coal×1 | charcoal×1 |
| `wheel` | nein | wheel | 48 | — | forge | smithing≥30 | wood_log×2, iron_bar×1 | wheel×1 |
| `gears` | nein | gears | 60 | — | forge | smithing≥50 | iron_bar×2 | gears×1 |
| `engineering_shop` | nein | engineering_shop | 120 | — | clear_ground | smithing≥60 | iron_bar×4, wood_log×8 |  |

## Ressourcen

| Id | Anzeige | kg | Liter | Verdirbt nach Ticks |
|---|---|---|---|---|
| `branch` | Ast | 1 | 2 | — |
| `wood_log` | Rohholz | 8 | 12 | — |
| `stone` | Bruchstein | 4 | 2 | — |
| `flint` | Feuerstein | 0.3 | 0.2 | — |
| `berry` | Beeren | 0.05 | 0.08 | 288 |
| `fiber` | Fasern | 0.1 | 0.4 | 4320 |
| `grain` | Getreide | 0.2 | 0.3 | 8640 |
| `iron_ore` | Eisenerz | 5 | 2 | — |
| `charcoal` | Holzkohle | 1 | 3 | — |
| `iron_bar` | Eisenbarren | 2 | 0.4 | — |
| `coal` | Kohle | 3 | 2.5 | — |
| `wheel` | Rad | 7 | 15 | — |
| `gears` | Zahnräder | 2.5 | 1.5 | — |
| `coin` | Mark | 0.01 | 0.005 | — |
| `stone_axe` | Steinaxt | 1.5 | 2 | — |
| `stone_pick` | Spitzhacke | 1.8 | 2 | — |
| `hoe` | Hacke | 1.2 | 1.5 | — |
| `anvil` | Steinamboss | 20 | 8 | — |
| `plow` | Pflug | 12 | 20 | — |

Masse und Volumen sind die JSON-Werte in Promille-Einheiten mal tausend. Die Tabelle wird aus denselben Daten erzeugt; eine handische Abweichung ist ein Fehler.
