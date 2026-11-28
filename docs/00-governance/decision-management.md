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

`PRAEZISIERT` ist kein Synonym für unfertig. Unfertiges ist `VORGESCHLAGEN` oder es existiert nicht. Das Register der Pre-0.1 enthält nur `ENTSCHIEDEN`.

Eine Ersetzung nennt die alte ID, die neue ID und den Satz, der nicht mehr gilt. Templates: [adr-template.md](../10-templates/adr-template.md).
