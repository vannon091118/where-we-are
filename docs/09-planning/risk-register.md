# Risiken

| Risiko | Gegenmittel |
|---|---|
| Pool des Pflugs ist im echten Spiel zu schnell oder zu zäh | nur `content/discoveries.json` ändern, keinen Codepfad |
| Trait-Drift wird über Jahrzehnte eine Kaste | Klemme und 35 Prozent Zug zur Mitte, Test auf ein Kind |
| Individuen-Kappe schlägt an der Grenze hin und her | Hysterese; Rückkehr erst unter Relevanz 200 für 1440 Ticks, nicht unter 150 in Spielersiedlung |
| Festkomma läuft über | milli-Punkte geklemmt, Mengen int64, Test an der Klemme |
| Ein zweiter Agent schreibt wieder eine Phasenliste | Preflight verlangt Reihenfolgesatz genau einmal |
| Preflight blockt sich am eigenen Bericht | Bericht unter `artifacts/`, Verzeichnis ist aus dem Quellscan ausgeschlossen |
| Java/libGDX/GWT-Altreferenz bleibt an anderer Stelle stehen | D-33 als ersetzt markieren und alle Architektur-/Governance-Verträge im selben PR angleichen |
| C++-Native-Extension funktioniert auf Android, aber nicht als HTML5/WASM | Phase-0-Prototyp als Gate; keine Simulationfeatures vorher |
| Öffentliche Extension-API koppelt die Simulation an Defold | C11-Core engine-unabhängig halten; ABI auf einfache versionierte Daten und Funktionen beschränken |
| Build-Service erhält privaten Extension-Code | lokalen/private Builder nutzen; Buildweg und Codefluss im POC prüfen |
| Kerncode hängt von Threads ab | `wasm-web` als Pflicht-Basispfad; Threads nur als optionaler, separat getesteter Pfad |
| `wasm_pthread-web` wird ohne Cross-Origin-Isolation ausgeliefert | COOP-/COEP-Anforderungen prüfen; nicht-threaded Fallback immer verfügbar halten |
| Cross-Origin-Isolation blockiert Drittressourcen oder Einbettungen | Phase 0 ohne Threads; vor Thread-Build alle Assets, Widgets und Hosting-Header prüfen |
| Defold-Lizenzhinweise fehlen im ausgelieferten Spiel | Lizenztext/Copyright-Hinweis in Credits, Lizenzscreen oder mitgelieferter Datei aufnehmen |
| Vercel-Hobby wird für ein später kommerzielles Spiel oder private Builds eingesetzt | Cloudflare Pages für statische Ausgabe bevorzugen; Vercel-Hobby-Bedingungen vor Nutzung prüfen |
| Web-Speicher wird gelöscht, begrenzt oder verweigert | IndexedDB-Fehler sichtbar; Export/Import und Recovery; niemals still überschreiben |
| Cloud-Sync überschreibt offline divergierte Saves | immutable Revisionen/Zweige, kein automatisches Zusammenführen |
| Cloud-Free-Tier-Limit oder CPU-Grenze wird erreicht | API klein halten, Quotas/Fail-Closed-Entscheidungen bewusst, lokale Spielbarkeit bleibt |
| Mobilgerät wird heiß oder pausiert im Hintergrund | feste Tickbudgets, kontrollierte Pause, reale Geräteprofile |
| 100.000 Einwohner funktionieren nur Desktop | Lastmessung je Zielgerät; keine Performancebehauptung ohne Protokoll |
