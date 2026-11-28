# Wissen, für den Spieler

Es gibt keine Forschungsleiste und keine Punkte, die man zuweist. Leute arbeiten. Die Siedlung merkt sich die Praxis. Irgendwann meldet das Spiel eine neue Erkenntnis. In der Werkstatt steht danach, was fehlt: Schmied, Eisen, Ort.

Zwei Bauern haben keine Obergrenze an Erfahrung. Was sie tun, addiert sich. Mehr Praxis, höhere Chance, nicht eine garantierte Erfindung am Freitag.

Ein gescheitertes Experiment verbraucht das, was es angefasst hat, und ist eine Weile lang keines nochmal. Der Pool bleibt.

Der Baum, über den Mechaniker zu Ingenieuren werden, ist Daten. Der Spieler sieht Personen, die die Arbeit können, und Erkenntnisse, die aufgehen. Debug darf den Baum zeigen.

Mechanik: [skills-knowledge-innovation.md](../05-simulation/skills-knowledge-innovation.md).

## Im Spiel jetzt

Die Siedlung merkt sich Praxis je Domäne. Jeder Arbeitstakt zählt; am Tageswechsel entscheidet ein Wurf, ob aus dem Pool eine Erkenntnis wird. Die Lage führt den nächsten Kandidaten mit Fortschritt („Wissen Abbau: 3,6 von 8,0 bis Verzimmter Schacht") und meldet danach „Neue Erkenntnis: …". Den Pool im Einzelnen zeigt nur Debug — im Spiel zählt die Arbeit, nicht die Zahl.

Ein Experiment kostet Material aus dem Lager. Fehlt es, bleibt der Kandidat stehen und der Tag ist vertan; der Pool bleibt.

Eine Erkenntnis schaltet eine Herstellung frei, und die Lage sagt es ohne Umschweife: „Herstellung frei: Schacht verzimmern — Erkenntnis Verzimmerter Schacht (Können Abbau 6, Fähigkeit 14)". Vorher steht der Rezeptknopf als „Schacht verzimmern · gesperrt" und nennt im Titel die fehlende Erkenntnis; ein Versuch davor wird mit „Dieses Verfahren ist noch nicht erkannt." abgewiesen.

Das **Können** wächst dort, wo gearbeitet wird: je 24 abgeschlossener Arbeitszyklen ein Punkt in der Domäne, bis 100. Es steht im Save und überlebt das Laden. Zusammen mit dem Pool ergibt es die Fähigkeit: `Können + Pool/25` — das Können trägt additiv, der Pool in der Größenordnung pool/25. Erkannte Verfahren fallen dadurch spürbar besser aus: jeder Zyklus liefert `Ertrag × (100 + Fähigkeit) / 100`. Was nicht erkannt ist, bleibt bei seiner Menge.
