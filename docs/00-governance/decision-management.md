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

`PRAEZISIERT` ist kein Synonym für unfertig. Unfertiges ist `VORGESCHLAGEN` oder `IN_PRUEFUNG` und wird in `open-decisions.md` geführt. D-34 ist entschieden; die Plattformabnahme bleibt davon getrennt und wird über Gate 0 belegt. Ein Beschluss ist keine Messung.

Eine Ersetzung nennt die alte ID, die neue ID und den Satz, der nicht mehr gilt. Templates: [adr-template.md](../10-templates/adr-template.md).
