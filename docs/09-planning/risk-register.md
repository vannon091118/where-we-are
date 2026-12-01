# Risiken

Status: `offen` gilt heute; `später` gehört zu einem eigenen Gate (Browser, Android, Hosting); `historisch` ist durch eine Entscheidung erledigt und kein Arbeitsauftrag; `erledigt` heißt, das Gegenmittel ist umgesetzt.

| Risiko | Gegenmittel | Status |
|---|---|---|
| Pool des Pflugs ist im echten Spiel zu schnell oder zu zäh | nur `content/discoveries.json` ändern, keinen Codepfad | offen |
| Trait-Drift wird über Jahrzehnte eine Kaste | Klemme und 35 Prozent Zug zur Mitte, Test auf ein Kind | offen |
| Individuen-Kappe schlägt an der Grenze hin und her | Hysterese; Rückkehr erst unter Relevanz 200 für 1440 Ticks, nicht unter 150 in Spielersiedlung | offen |
| Festkomma läuft über | milli-Punkte geklemmt, Mengen int64, Test an der Klemme | offen |
| Ein zweiter Agent schreibt wieder eine Phasenliste | Preflight verlangt Reihenfolgesatz genau einmal | offen |
| Preflight blockt sich am eigenen Bericht | Bericht unter `artifacts/`, Verzeichnis ist aus dem Quellscan ausgeschlossen | erledigt |
| Java/libGDX/GWT-Altreferenz bleibt an anderer Stelle stehen | D-33 als ersetzt markieren und alle Architektur-/Governance-Verträge im selben PR angleichen | historisch |
| C++-Native-Extension funktioniert auf Android, aber nicht als HTML5/WASM | Phase-0-Prototyp als Gate; keine Simulationfeatures vorher | historisch |
| Öffentliche Extension-API koppelt die Simulation an Defold | C11-Core engine-unabhängig halten; ABI auf einfache versionierte Daten und Funktionen beschränken | historisch |
| Build-Service erhält privaten Extension-Code | lokalen/private Builder nutzen; Buildweg und Codefluss im POC prüfen | historisch |
| Kerncode hängt von Threads ab | `wasm-web` als Pflicht-Basispfad; Threads nur als optionaler, separat getesteter Pfad | später |
| `wasm_pthread-web` wird ohne Cross-Origin-Isolation ausgeliefert | COOP-/COEP-Anforderungen prüfen; nicht-threaded Fallback immer verfügbar halten | später |
| Cross-Origin-Isolation blockiert Drittressourcen oder Einbettungen | Phase 0 ohne Threads; vor Thread-Build alle Assets, Widgets und Hosting-Header prüfen | später |
| Defold-Lizenzhinweise fehlen im ausgelieferten Spiel | Lizenztext/Copyright-Hinweis in Credits, Lizenzscreen oder mitgelieferter Datei aufnehmen | historisch |
| Vercel-Hobby wird für ein später kommerzielles Spiel oder private Builds eingesetzt | Cloudflare Pages für statische Ausgabe bevorzugen; Vercel-Hobby-Bedingungen vor Nutzung prüfen | später |
| Web-Speicher wird gelöscht, begrenzt oder verweigert | IndexedDB-Fehler sichtbar; Export/Import und Recovery; niemals still überschreiben | später |
| Cloud-Sync überschreibt offline divergierte Saves | immutable Revisionen/Zweige, kein automatisches Zusammenführen | später |
| Cloud-Free-Tier-Limit oder CPU-Grenze wird erreicht | API klein halten, Quotas/Fail-Closed-Entscheidungen bewusst, lokale Spielbarkeit bleibt | später |
| Mobilgerät wird heiß oder pausiert im Hintergrund | feste Tickbudgets, kontrollierte Pause, reale Geräteprofile | später |
| 100.000 Einwohner funktionieren nur Desktop | Lastmessung je Zielgerät; keine Performancebehauptung ohne Protokoll | offen |
| Raylib-Pin wird still verändert | SHA im Fetch-Skript prüfen; abweichender Tarball bricht den Build | offen |
| Raylib/OpenGL 2.1 fehlt auf einem Zielrechner | Fenster-Start prüfen; Fehler sichtbar melden, keinen stillen Fallback behaupten | offen |
| Statische Raylib-Bindung verdeckt CVEs | Pin bei jedem Engine-Slice prüfen; Aktualisierung nur als eigener Beleg | offen |
| Host dupliziert Simulationsregeln | Host liest Views und schickt Commands; Review und Tests prüfen, dass keine Regel im Host liegt | offen |
| Gelände wird erneut in der Darstellung erzeugt | D-72: Kernkarte mit Version und Digest; Preview und Host lesen nur die View; eine zweite Generatorimplementierung ist ein Review-Block | erledigt |
| Zwei Paletten deuten denselben Schlüssel verschieden | eine globale Palette, Kompatibilitätskopie im Preflight verglichen, keine dritte Tabelle | offen |
| Wechsel der Generatorversion verschiebt alte Spielstände | Geländekarte und Version stehen im Save; Änderung nur als neue Version mit eigenem Beleg | offen |
| 480×270 wird von Welt und UI gleichzeitig belegt | Welt im Puffer, UI im Bildschirmraum; M3-Schale bleibt Dev-UI | erledigt |
| Preview wächst weiter als zweiter Client | D-75: eingefroren, liest Kern-Views, keine Feature-Arbeit; Löschung erst nach Host-Parität | erledigt |
| `host/` wächst über die Hotzone | bei `hard_cap` 500 aus `config/loc-limits.json` oder dem Host-Vorschlag teilen: Fenster, Darstellung, Eingabe | offen |

`historisch` heißt: durch D-33, D-34, D-49 oder D-79 entschieden, kein offener Arbeitsauftrag. Die sieben Defold-Dateien wurden nach `legacy/defold/` verschoben; `legacy/` ist seit 01.12.2026 versioniert, aber nicht im Scan und nicht im Build. Eine Reaktivierung wäre eine neue Entscheidung mit eigenem Beleg.
