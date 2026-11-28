# Risiken

| Risiko | Gegenmittel |
|---|---|
| Pool des Pflugs ist im echten Spiel zu schnell oder zu zäh | nur content/discoveries.json ändern, keinen Codepfad |
| Trait-Drift wird über Jahrzehnte eine Kaste | Klemme und 35 Prozent Zug zur Mitte, Test auf ein Kind |
| Individuen-Kappe schlägt an der Grenze hin und her | Hysterese; Rückkehr erst unter Relevanz 200 für 1440 Ticks, nicht unter 150 in Spielersiedlung |
| Festkomma läuft über | milli-Punkte geklemmt, Mengen int64, Test an der Klemme |
| Ein zweiter Agent schreibt wieder eine Phasenliste | Preflight verlangt Reihenfolgesatz genau einmal |
| Preflight blockt sich am eigenen Bericht | Bericht unter artifacts/, Vokabular ohne Markerwörter |
| Alte Stack-Dokumente bleiben widersprüchlich | D-33 als ersetzt markieren, zentrale Plattformdocs aktualisieren, README auf den Status verweisen |
| C++-Native-Extension funktioniert auf Android, aber nicht als HTML5/WASM | Phase-0-Prototyp als Gate; keine Simulationfeatures vorher |
| Defolds C++ SDK API reicht nicht für benötigte Engine-Anbindung | C++-Core engine-unabhängig halten; Extension auf kleine ABI-Brücke begrenzen; bei Blockade Stack neu bewerten |
| Native Build-Service erhält privaten Extension-Code | lokalen/private Builder nutzen; Buildweg und Codefluss im POC prüfen |
| Web-Speicher wird gelöscht, begrenzt oder verweigert | IndexedDB-Fehler sichtbar; Export/Import und Recovery; niemals still überschreiben |
| Cloud-Sync überschreibt offline divergierte Saves | immutable Revisionen/Zweige, kein automatisches Zusammenführen |
| Cloud-Free-Tier-Limit oder CPU-Grenze wird erreicht | API klein halten, Quotas/Fail-Closed-Entscheidungen bewusst, lokale Spielbarkeit bleibt |
| Mobilgerät wird heiß oder pausiert im Hintergrund | feste Tickbudgets, kontrollierte Pause, reale Geräteprofile |
| 100.000 Einwohner funktionieren nur Desktop | Lastmessung je Zielgerät; keine Performancebehauptung ohne Protokoll |
