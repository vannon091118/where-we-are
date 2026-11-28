# Risiken

| Risiko | Gegenmittel |
|---|---|
| Pool des Pflugs ist im echten Spiel zu schnell oder zu zäh | nur `content/discoveries.json` ändern, keinen Codepfad |
| Trait-Drift wird über Jahrzehnte eine Kaste | Klemme und 35 Prozent Zug zur Mitte, Test auf ein Kind |
| Individuen-Kappe schlägt an der Grenze hin und her | Hysterese: zurück erst unter Relevanz 200 für 1440 Ticks, und nicht unter 150 in der Spielersiedlung |
| Festkomma läuft über | milli-Punkte sind geklemmt, Mengen sind int64, Test an der Klemme |
| Ein zweiter Agent schreibt wieder eine Phasenliste | Preflight verlangt den Reihenfolgesatz genau einmal |
| Preflight blockt sich am eigenen Bericht | Bericht unter `artifacts/`, Vokabular der Überschriften ohne Markerwörter |
| Java-21-Code wird auf einer 17er Laufzeit „grün gerechnet“ | kein solcher Lauf gilt als Beleg |
