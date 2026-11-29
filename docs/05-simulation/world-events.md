# Weltlagen und Kriegsfolgen

Stand 29.11.2026. Diese Seite beschreibt die Ereignisse der
[Langzeit-Welt](longterm-world.md), die mehrere Systeme gleichzeitig
verändern. Sie ist kein zweiter Zustand: Jede Wirkung läuft über dieselben
Regionen, Bevölkerungen und Vorräte, die auch der Jahreslauf liest.

## Feste Reihenfolge

1. **Weltlage** — Seuche oder Aufschwung, global.
2. **Umwelt** — Klimafenster, Wetter, lokale Umweltlage.
3. **NPC-Arbeit** — Wachstum, Verbrauch, Siedlungen, Wanderung.
4. **Handel** — Karawanen buchen Überschuss um.
5. **Fraktionen** — Krieg, Beute, Schaden, Besitzwechsel.

Die Reihenfolge ist Vertrag. Eine Weltlage vor der Arbeit verändert die
Nahrungsgrundlage, mit der Wachstum und Kriegsneigung rechnen. Ein Krieg nach
dem Handel sieht die bereits verschobenen Vorräte. Die Darstellung liest nur
das Ergebnis; sie erzeugt keine Wirkung.

## Weltlagen

Die Ziehung hängt an Seed und absoluter Jahreszahl, nicht an einem sichtbaren
Kalender. Alle 19 Jahre entscheidet ein Wurf, ob eine Lage eintritt; die
Wahrscheinlichkeit liegt bei 30 Prozent.

| Lage | Wirkung | Positiv | Negativ |
|---|---|---|---|
| Seuche | 2–7 % Bevölkerung, Nahrung und je 1–2 Werkstoffe je Region | — | Menschen, Vorräte |
| Aufschwung | 3–8 Nahrung, 1–3 Werkstoffe, 1–2 % Bevölkerung je Region | Vorräte, Wachstum | — |

Weltlagen zählen als `world_events` im View und im Jahressatz. Sie verändern
den Zustand vor allen anderen Modulen; dadurch sind sie in der Spur sichtbar,
ohne dass die Anzeige eine eigene Wahrheit hält.

## Krieg: Kosten und Beute

Krieg ist kein abstrakter Sieg. Beide Seiten verlieren Bevölkerung; beide
verlieren Nahrung (`war_damage`). Der Sieger nimmt Nahrung aus der
unterlegenen Region (`war_loot`). Ein hungriger Sieger (unter 30 Nahrung)
plündert stärker, besetzt aber kein Land. Landnahme braucht mindestens 25
Nahrung, einen Bevölkerungsvorsprung von 3:2 und den Trefferwurf.

Die Kriegsneigung ist nicht konstant:

- knappe Vorräte auf einer Seite erhöhen sie,
- zwei volle Lager senken sie,
- die Beutemenge hängt von der Nahrungslage des Siegers ab.

Damit hat derselbe Krieg je nach Weltlage unterschiedliche Folgen: Der Sieger
kann satt und territorial gewinnen, hungrig nur plündern oder in einer
Abnutzung ohne Landwechsel enden. Für die unterlegene Seite ist jeder Ausgang
negativ; für den Sieger ist Beute oder Land der positive Teil.

## Abhängigkeiten

| Auslöser | Umwelt | NPC-Arbeit | Handel | Fraktionen | Spur |
|---|---|---|---|---|---|
| Seuche | senkt Vorräte | bremst Wachstum | weniger Überschuss | mehr Kriegsneigung | `world_events` |
| Aufschwung | füllt Vorräte | trägt Wachstum | mehr Überschuss | weniger Kriegsneigung | `world_events` |
| Krieg | zerstört Nahrung | kostet Menschen | unterbricht Grenzhandel nicht, verschiebt aber Vorräte | Beute, Schaden, Besitz | `wars`, `war_loot`, `war_damage` |
| Handel | verändert Vorräte | keine direkte Wirkung | bucht Überschuss um | Kriegsneigung sinkt bei vollen Lagern | `trades` |

Diese Matrix ist der Freigabevertrag für die Ereignisse: Eine neue Wirkung
braucht einen Eintrag hier, einen Test und einen Spurwert. Ein Ereignis, das
nur in der Anzeige existiert, ist ungültig.

## Überlappungsnachweis

Der Lauf mit Seed 1, Startjahr 60 und allen vier Modulen über 10.000 Jahre
zeigt die Gleichzeitigkeit nicht als Behauptung, sondern als Spur: Im Jahr
**2660** treten eine Seuche, Krieg, Wetter, Handel und Wanderung gemeinsam
auf.
Über den Lauf sind es **161 Weltlagen**, **1.393 Kriege**, **3.824 Handelsfahrten**,
**398 Wanderungen** und **857 Kriege mit hungrigem Sieger**. Die Prüfkette ist
`7a839c757e31a8e2`; der unabhängige Python-Prüfer bestätigt sie aus
`artifacts/longterm-trace.csv` und prüft zusätzlich alle **120.000
Regionssätze** aus `artifacts/longterm-regions.csv`.

Jeder Regionssatz nennt Anfangsstand, Endstand und die Beiträge von
`world_event`, `weather`, `disaster`, `npc`, `migration`, `trade`, `war`,
`war_loot` und `war_damage`. Die Summe geht ohne Rest auf; einen separaten
Klemmenposten gibt es nicht. Der Test
`longterm: region causes add up under overlap` schlägt fehl, sobald eine
Zeile abweicht; der Python-Prüfer ebenso. Die Matrix beschreibt damit nicht
nur Absicht, sondern die gebuchte Wirkung.

## Extremfall

Der separate Lauf `longterm_war_scenario 16 100000` wählt Seed 13 als
kriegerischste von 16 Welten über 100.000 Jahre. Er bucht 14.540 Kriege,
1.563 Weltlagen und 29.822 Umweltlagen in 13.542 Jahren mit mindestens einem
Krieg. Alle 14.540 Kriege stehen als getrennte Paare in
`artifacts/longterm-extreme-war.csv`; die 29.080 Stadtzeilen sind zwei Zeilen
je Krieg, auch bei mehreren gleichzeitigen Kriegen. Das stärkste Paar, Stadt 9
gegen Stadt 10, hat 2.033 Kriege:

| Jahr | Stadt | Gegner | Seite | pop_war | food_loot | food_damage |
|---:|---:|---:|---|---:|---:|---:|
| 2109 | 9 | 10 | strong | -15 | +4 | -5 |
| 2109 | 10 | 9 | weak | -5 | -4 | -1 |
| 39513 | 10 | 9 | strong | -39 | +1 | -3 |
| 39513 | 9 | 10 | weak | -43 | -1 | -5 |

Über alle Kriegsjahre des Paares: 65.013 Bevölkerungsverlust, +7.349 Beute
und -7.349 Gegenbuchung, 12.083 Schaden. Stadt 9 trägt -43.477 Bevölkerung,
+7.280/-69 Beute und -6.366 Schaden; Stadt 10 trägt -21.536, +69/-7.280 und
-5.717. Beide Seiten zeigen über ihre gesamten Kriegsjahre positive und
negative Beute sowie negative Bevölkerungs- und Schadensfolgen. Jede
Stadtzeile ist nicht-null; der Extrempfad öffnet die früher geklemmten
Kriegsfolgen, statt sie als 0 zu deklarieren. Der Kriegs-Ledger
`artifacts/longterm-extreme-war-ledger.csv` enthält genau eine Zeile je
Stadt-Jahr-Schlüssel: 29.080 Stadtzeilen ergeben 28.564 Ledger-Zeilen und
516 Doppelstadtzeilen, die in den `*_assigned`-Summen stecken. Die Prüfkette
des Extremlaufs ist `09642dd20d6f1fcf`; der Standardlauf bleibt bei
`7a839c757e31a8e2`.

## Prüfungen

- `longterm: world events are varied` — 10.000 Jahre Umweltmodul, Weltlagen
  treten auf, andere Zähler bleiben bei null, Grenzen halten.
- `longterm: war loots and destroys` — acht Seeds, Krieg erzeugt Beute und
  Schaden, Bevölkerung bleibt positiv.
- `longterm: war-only extremes stay bounded` — 100.000 Jahre nur Fraktionen,
  keine fremden Zähler, Grenzen halten.
- `longterm: world trace counts all effects` — Summen aus 2.000 Jahressätzen
  stimmen mit dem View und der Kette überein.
- `longterm: region causes add up under overlap` — 10.000 Jahre, 120.000
  Regionssätze: Anfangsstand plus Ursachen ergibt exakt den Endstand;
  Überlappung im Jahr 2660, hungrige Sieger vorhanden.

## Grenze

Die Ereignisse sind Jahresaggregate auf Regionsebene. Sie erzeugen keine
Bürgerbiografie und keinen dauerhaften Event-Stream; der Prüfpfad ist die
Jahres- und Regionsspur. Einzelne Bürger, persönliche Entscheidungen und ein persistenter
Kausal-Eventlog bleiben eigenen Scheiben vorbehalten.
