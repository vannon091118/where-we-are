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
| Gemeinsamer Core nutzt Java-21- oder JDK-Funktionen, die GWT nicht transpiliert | früher HTML5-Prototyp; GWT-kompatible Sprach-/API-Grenze im Core erzwingen; Browser-Build in CI |
| Desktop-Test besteht, Android oder Browser weicht bei RNG/Hash ab | Golden Vectors und identische Replay-Tests auf allen drei Zielen |
| Browser-Speicher wird gelöscht, begrenzt oder verweigert | IndexedDB-Fehler sichtbar melden; Export/Import anbieten; lokale Saves nie still überschreiben |
| Cloud-Sync überschreibt zwei offline divergierte Spielstände | unveränderliche Save-Zweige; keine automatische Zusammenführung |
| Mobilgerät wird heiß oder pausiert im Hintergrund | feste Tickbudgets, kontrollierte Pause im Hintergrund, reale Geräteprofile |
| 100.000 Einwohner funktionieren nur im Desktop-Profil | Lastmessung je Zielgerät; keine plattformübergreifende Performancebehauptung ohne Protokoll |
