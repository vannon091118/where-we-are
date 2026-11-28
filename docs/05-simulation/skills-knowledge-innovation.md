# Fähigkeiten, Körper, Pool, Erkenntnis

Drei Ebenen, die nicht ineinander fallen:

1. **Körper.** Stärke und Intellekt, milli-Punkte, vererbbar, durch Arbeit verschiebbar.
2. **Können.** Schmieden, Ackern, als ganze Zahlen von 0 bis 100, gelernt, nicht vererbt.
3. **Wissen der Siedlung.** Pool je Domäne, Entdeckungen, Herstellbarkeit.

## Körper

Quelle `content/traits.json`. Ein Schritt alle dort genannten Arbeitsticks. Bergbau hebt die Stärke und senkt den Intellekt um die genannten milli-Punkte. Felder heben vor allem die Stärke, ein wenig den Verstand. Mechaniker brauchen beide Schwellen und heben vor allem den Verstand. Ingenieure brauchen die Schwellen plus die Erkenntnis `gears` in dieser Siedlung.

Klemme an den JSON-Grenzen. Niemand wird durch einen Beruf eine andere Art. Ein Jahr unter Tage ist spürbar und nicht grotesk, weil der Schritt klein ist.

Kinder: Anteil Eltern und Anteil Mitte, Gewichte in der JSON, Trait-Seed nur als kleiner deterministischer Rest aus der Geburts-Id. Keine starre Berufsvererbung. Der Beruf des Kindes kommt aus der Welt, in die es hineinwächst, der Körper ist nur die Neigung.

Unterrollen liegen im Könnensprofil. Die Kohorte bleibt `CRAFT`. In der Aggregation ist der Anteil der Unterrollen ein Histogramm, kein neuer Schlüssel.

## Pool

Quelle `content/practice.json`. Je Siedlung und Domäne. Ein Arbeitstick gibt die dort genannte Einheitenformel, ganzzahlig gerundet Richtung null. Keine persönliche Obergrenze. Der Pool hat keine Obergrenze. Wiederholtes stumpfes Arbeiten ohne neue Erkenntnis erzeugt weiter Einheiten; die Wahrscheinlichkeit sättigt über die Formel, nicht über einen Deckel, den jemand „maximalen Erfahrungswert“ nennt.

Die Kultursumme der Siedlungspools beeinflusst nur, wie schnell eine schon gemachte Erkenntnis in eine andere Siedlung derselben Kultur sickert. Sie würfelt keine erste Erfindung für ein Dorf, das nie gesät hat.

## Pipeline

`INELIGIBLE`, `ELIGIBLE`, `EXPERIMENTING`, `FAILED`, `DISCOVERED`, `SPREADING`, `RETAINED`, `CRAFTABLE`, `IN_USE`.

- ELIGIBLE, wenn der Pool die Schwelle erreicht und Voraussetzungen da sind
- EXPERIMENTING für die Dauer aus der Entdeckung, Material wird beim Start verbraucht; fehlt es, bleibt der Stand ELIGIBLE und der Tageswurf ist vertan
- FAILED für einen Tag, dann ELIGIBLE, Pool unangetastet
- DISCOVERED: die Siedlung kennt das Verfahren
- SPREADING: andere Siedlungen derselben Kultur können es übernehmen, ohne eigenen Erstwurf, sobald ihre Praxis die halbe Schwelle hat
- RETAINED: solange mindestens ein Könner mit Skill über der Erfolgsschwelle lebt oder eine Aufzeichnung in einer Stätte liegt
- CRAFTABLE: das Rezept ist bekannt und in der Siedlung existiert eine Stätte, die es räumlich könnte
- IN_USE: mindestens ein Output-Lot wurde erzeugt und ist nicht nur reserviert

Geht der letzte Könner und die Aufzeichnung verloren, fällt RETAINED auf DISCOVERED zurück, nicht auf nichts. Die Erkenntnis bleibt als Ereignis. CRAFTABLE fällt weg, bis wieder jemand kann.

## Wurf

Einmal am Tag, Phase KNOWLEDGE, pro Siedlung und Kandidat. Wahrscheinlichkeit in Tausendsteln: Minimum aus Tageskappe und `pool * 1000 / (pool + halfSaturation)`. Vergleich gegen den Wissensstrom. Erfolgschance des Experiments selbst steht an der Entdeckung und hängt davon ab, ob jemand mit dem nötigen Skill am Ort ist.

Bedarf ändert nur das Gewicht, welche Kandidaten überhaupt in den Wurf kommen: leere Mägen bevorzugen `FARMING`, lange Wege `MECHANICS`, Überfälle `ADMINISTRATION` im Sinne von Organisation. Bedarf erzwingt keinen Erfolg.

## Was der Spieler sieht

`Neue Erkenntnis: {discovery}`. Danach, wenn er den Gegenstand bauen will und nicht kann: `Herstellung blockiert: {missing}`. Der Pflug nennt in diesem Fall den Schmied, das Eisen oder die Schmiede. Den Pool zeigt nur Debug.

## Daten

- `plow` (Pflug), Domäne FARMING, braucht nichts, Rezept `plow`
- `irrigation` (Bewässerung), Domäne FARMING, braucht ['plow'], Rezept `irrigation_ditch`
- `crop_rotation` (Fruchtfolge), Domäne FARMING, braucht ['irrigation'], Rezept `crop_rotation`
- `timbered_shaft` (Verzimmerter Schacht), Domäne EXTRACTION, braucht nichts, Rezept `timbered_shaft`
- `coal_sorting` (Kohlesortierung), Domäne EXTRACTION, braucht ['timbered_shaft'], Rezept `coal_sorting`
- `wheel` (Rad), Domäne MECHANICS, braucht ['plow'], Rezept `wheel`
- `gears` (Zahnräder), Domäne MECHANICS, braucht ['wheel'], Rezept `gears`
- `engineering_shop` (Ingenieurswerkstatt), Domäne MECHANICS, braucht ['gears'], Rezept `engineering_shop`

Schwellen stehen nur in `content/discoveries.json`.

## Stand im Kern (Zyklus 27)

Umgesetzt ist die erste Hälfte: **Pool und Tageswurf**.

- `simcore/src/world_knowledge.c` führt `practice[10]` (Domäne → Pool) und `discoveries[8]` mit `known`-Bit. Jeder Arbeitstakt an einem Ort schreibt `PRACTICE_UNITS_PER_TICK` (2, aus `content/practice.json` ohne den Könnensanteil) in die Domäne des Rezepts; ohne Rezept gilt `FORAGING`. Ohne Arbeitsplatz nichts.
- Der Tageswurf läuft in `world_step_knowledge` vor der Eroberung: einmal je Kandidat, `min(350, pool * 1000 / (pool + halfSaturation))` gegen einen eigenen Strom aus Seed, Tag und Kennung. Der Weltzähler bleibt unangetastet, Karawanen und Vorgeschichte verschieben sich nicht.
- Material: `input`/`input_amount` werden im Erfolgsfall aus dem Lager abgezogen. Fehlt es, bleibt der Kandidat offen — der Tag ist vertan, der Pool unangetastet. `requires` blockiert Folgeschritte.
- Save-Version 9: `SAVE_KNOWLEDGE_SIZE` 96 Byte im Basisblock (10 Pools × 8, 8 Erkennungsbytes, `discovery_events`, `last_discovery`). Die Goldhashes der gesättigten Welt sind deshalb einmalig neu gemessen.
- Der Host meldet Rezepte mit `domain` an (`content/recipes.json` → `practiceDomain`) und die Kandidaten aus `content/discoveries.json` (`discovery <Id> <Domäne> <Schwelle> <Halbwert> <Bedarf> <Material> <Menge>`). Kennungen sind die Position in der zusammengeführten Rezeptliste plus eins.

## Stand im Kern (Zyklus 28)

Umgesetzt ist auch die zweite Hälfte: **Können und Freischaltung**.

- **Können je Siedlung und Domäne** (`simcore/src/world_skill.c`): `skill[10]` als ganze Zahl 0–100, dazu `skill_work[10]` als Zähler zum nächsten Punkt. Ein Punkt je 24 abgeschlossener Arbeitszyklen in der Domäne der Tätigkeit; ohne Arbeitsplatz wächst nichts. Bewusst je Siedlung und nicht je Person: die Roadmap verlangt „Skill 40" für den Pflug, also eine Größe der Siedlung; persönliche Werte bleiben der späteren Kohorten-/Personenrunde vorbehalten.
- **Zwei Beiträge, eine Fähigkeit:** `world_practice_tick` schreibt jetzt `2 + Können/25` Einheiten je Arbeitstakt in den Pool (vorher die feste 2). Die effektive Fähigkeit ist `world_domain_ability = skill + pool / 25` (`content/practice.json` → `ability`): das Können trägt additiv, der Pool in der Größenordnung pool/25, ohne Kappe.
- **CRAFTABLE-Gate:** `simcore_recipe_t.requires_discovery`, Fehler `SIMCORE_ERR_RECIPE_LOCKED = -29`. Die Sperre steht in `assign_recipe` **vor** Ort, Werkzeug und Material und wird in `world_run_recipe` erneut geprüft. `simcore_get_recipe` liefert `unlocked`, `requires`, `skill`, `ability`; der Host meldet die Kandidatenkennung als Zahl an.
- **Erkannte Verfahren fallen besser aus:** jeder Zyklus eines Rezepts mit erfüllter Voraussetzung liefert `Ertrag × (100 + Fähigkeit) / 100`. Rezepte ohne Voraussetzung bleiben bei ihrer Menge — deshalb ändern sich die bestehenden Erträge nicht.
- **Mehrfachmaterial (M3.4):** Ein Rezept kann neben dem Hauptmaterial bis zu drei weitere Posten tragen (`simcore_add_recipe_input`). Der Kern prüft alle vor der Buchung und verbraucht sie gemeinsam; eine Spitzhacke braucht damit wirklich Ast, Stein und Feuerstein. Die Posten sind Inhalt wie das Rezept und stehen nicht im Save.
- **Save-Version 10:** 126 Byte Wissensblock (zusätzlich `skill` und `skill_work`). Version 9 lädt weiter und beginnt mit Können 0. Die Goldhashes der gesättigten Welt sind einmalig neu gemessen: Format **und** Regel ändern sich in der arbeitenden Welt.

Noch offen: die Pipeline-Stände `EXPERIMENTING`/`FAILED` mit eigener Experimentdauer (heute entscheidet der Tageswurf in einem Schritt), `SPREADING` über die Kultur, `RETAINED` an Könner und Aufzeichnung, die Erfolgsschwelle `successSkill` am Experiment und persönliches Können je Person.
