# Entscheidungen

Status, und nur diese: `VORGESCHLAGEN`, `IN_PRUEFUNG`, `ENTSCHIEDEN`, `PRAEZISIERT`, `ABGELEHNT`, `ERSETZT`.

| Status | Bedeutung |
|---|---|
| VORGESCHLAGEN | liegt vor, gilt nicht |
| IN_PRUEFUNG | wird gegen die Verträge gelesen |
| ENTSCHIEDEN | gilt |
| PRAEZISIERT | gilt, und eine spätere Runde hat die Formulierung enger gemacht |
| ABGELEHNT | gilt nicht |
| ERSETZT | galt, eine neuere ID hat sie abgelöst |

`PRAEZISIERT` ist kein Synonym für unfertig. Unfertiges ist `VORGESCHLAGEN` oder `IN_PRUEFUNG` und wird in `open-decisions.md` geführt. Das Register kann deshalb offene Plattformentscheidungen enthalten. D-34 ist aktuell ein solcher Vorschlag; es wird erst nach dem Android-/HTML5-Prototyp und den dort beschriebenen Belegen geschlossen.

Eine Ersetzung nennt die alte ID, die neue ID und den Satz, der nicht mehr gilt. Templates: [adr-template.md](../10-templates/adr-template.md).
