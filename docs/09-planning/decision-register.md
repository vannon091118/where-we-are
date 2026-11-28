# Entscheidungsregister

Statusvokabular: VORGESCHLAGEN, IN_PRUEFUNG, ENTSCHIEDEN, PRAEZISIERT, ABGELEHNT, ERSETZT.

| ID | Status | Thema | Festlegung |
|---|---|---|---|
| D-01 | ERSETZT | Stack | Früher nativer Desktop-Java/LWJGL/OpenGL/Maven-Vorschlag; ersetzt durch D-33, dessen Plattformwahl nun von D-34 überprüft wird. |
| D-02 | ENTSCHIEDEN | Phasen | Genau eine Reihenfolge. Steht nur in content/kernel.json und simulation-kernel.md. |
| D-03 | ENTSCHIEDEN | Kamera | Kamera, FPS und Wanduhr sind kein Simulationsinput und nicht Teil des Zustandshash. |
| D-04 | ENTSCHIEDEN | PersonId | Vergabe bei Geburt oder Gründung aus Weltseed. Individualisierung vergibt nie neue Id. |
| D-05 | ENTSCHIEDEN | Modi | Nur INDIVIDUAL und AGGREGATED. Kein dritter Modus. Eine Person zählt genau einmal. |
| D-06 | ENTSCHIEDEN | Kohorten | Schlüssel nur settlementId, lifeStage, occupationBand. Obergrenze 3072. Keine versteckte Personenliste. |
| D-07 | ENTSCHIEDEN | Tick | 1 Tick = 10 Spielminuten. 144 Ticks = 1 Tag. Renderziel 60 FPS, davon entkoppelt. |
| D-08 | ENTSCHIEDEN | Geld | Konto plus Münz-Lot, doppelte Buchführung, Owner Economy, Schreiben nur in ECONOMY oder eigener INTAKE-Scheibe. |
| D-09 | ENTSCHIEDEN | Bootstrap | Handsammlung und Steinaxt sind Startrezepte. Pflug ist Erkenntnis und braucht Schmiede. |
| D-10 | ENTSCHIEDEN | Wissen | Siedlungspool ohne Personenobergrenze. Pipeline inklusive FAILED. Kein Forschungspunkt, kein sichtbarer Baum. |
| D-11 | ENTSCHIEDEN | Körper | Beruf driftet Stärke und Intellekt in milli-Punkten. Kinder regressieren zur Mitte. Mechaniker gleichen Bergbau aus. |
| D-12 | ENTSCHIEDEN | Lots | Zustände AVAILABLE, RESERVED, IN_TRANSIT, LOST, PLUNDERED, DAMAGED, CONSUMED. DELIVERED ist Event. |
| D-13 | ENTSCHIEDEN | Kausalkette | Bestand geht durch Logistik in Produktion. Produktion liest keine fernen Güter. |
| D-14 | ENTSCHIEDEN | Vorgeschichte | 40 Jahre nur als Kohorten, Wandbudget 2000 ms auf Referenzmaschine. Kein vollständiger Individualverlauf. |
| D-15 | ENTSCHIEDEN | Ebenen | World, Region, Settlement, Site, Cell. Ein geladenes Gebiet ist Scheduler-Scope, keine eigene Ebene. |
| D-16 | ENTSCHIEDEN | Priorität | Sortierung tick, phase, priorityClass, sequence, commandId. Klassen PLAYER, INSTITUTION, INDIVIDUAL, BACKGROUND. |
| D-17 | ERSETZT | Schnittstelle | Kohorten existieren ab erstem Simulationsskelett, nicht als späterer Umbau. Ersetzt durch D-28. |
| D-28 | ENTSCHIEDEN | Kohorten MVP | Kohorten existieren erst ab Phase 2. MVP mit 48 Individuen kommt ohne Kohorten aus. |
| D-29 | ENTSCHIEDEN | MVP-Meilenstein | MVP: „Zehn Spieltage, Spieler sammelt 42 Nahrung, überlebt Tag 1–10.“ |
| D-30 | ENTSCHIEDEN | Maßstab | Bis 16 Regionen, 100000 Menschen Entwurfskappe, höchstens 500 Individuen pro Siedlung. |
| D-31 | ENTSCHIEDEN | Oberfläche | Spieler sieht Freischaltungen und Engpässe. Baum und Pools nur im Debug. |
| D-32 | ENTSCHIEDEN | Recht | Spieler erlässt Gesetze. Besetztes Gericht wendet sie an. Vorher ist Spieler das Gericht. |
| D-33 | ERSETZT | Plattform und Hybrid-Speicher | Der bisherige Java/libGDX/GWT-Vorschlag wird von D-34 neu bewertet. |
| D-34 | ENTSCHIEDEN | Engine, Core, Hosting | Defold für Android/Browser, Desktop ergänzend; engine-unabhängiger C++-Simulationskern über kleine Native Extension; Lua nur Engine-/UI-/Input-Glue. Lokal/offline first. Cloudflare Pages als Web-Auslieferung, Workers und Datendienste nur bei Bedarf. Die Simulation erhält keine Engine-Abhängigkeit: Defold darf die Welt darstellen und Eingaben liefern, aber nicht die maßgebliche Wahrheit über Bevölkerung, Wirtschaft, Wissen oder Zeit besitzen. Abnahme durch Android-/HTML5-POC, identisches Replay, Save roundtrip, Build-Privacy und reale Performanceprofile. |
| D-35 | VORGESCHLAGEN | Kohorten MVP | Kohorten erst ab Phase 2, MVP kommt ohne Kohorten aus. D-17 ersetzt durch D-35, nicht still umgedeutet. |
| D-36 | ENTSCHIEDEN | Spielwelt | Eine persistente, hierarchisch generierte Welt. Keine getrennten Simulationswelten für Spieler, NPCs und Fraktionen. |
| D-37 | ENTSCHIEDEN | Zeit | Echtzeit mit Pause und fester Simulations-Taktung. Render-FPS beeinflussen niemals den Weltzustand. |
| D-38 | ENTSCHIEDEN | Kausalität | Jede relevante Zustandsänderung entsteht durch einen nachvollziehbaren Befehl, ein Ereignis oder einen Simulationsprozess. |
| D-39 | ENTSCHIEDEN | Ereignisse | Ereignisgetrieben, aber nicht event-only. Bedürfnisse, Arbeit, Produktion und Logistik laufen kontinuierlich nach festen Regeln. Ein Ereignis ist die sichtbare Konsequenz einer Welt, nicht deren Ersatz. |
| D-40 | ENTSCHIEDEN | Spielerrolle | Höchste politische Führungsinstanz. Der Spieler setzt Gesetze, Prioritäten und Institutionen, kontrolliert aber nicht magisch jeden Menschen. |
| D-41 | ENTSCHIEDEN | Weltwissen | Der Spieler sieht Informationen, die seine Gesellschaft tatsächlich kennen kann. Keine allwissende globale Benutzeroberfläche. |
| D-42 | ENTSCHIEDEN | Bevölkerung Hybrid | Jeder Bewohner besitzt eine logische Existenz. Individuen werden detailliert simuliert wenn beobachtet, relevant oder in wichtigen Prozessen verwickelt. Nicht beobachtete Bewohner werden statistisch über Gruppen und Kohorten berechnet. Die statistische Darstellung darf keine zweite Wirtschaft und keine abweichenden Regeln bekommen. Bei Relevanz wird ein individueller Zustand materialisiert. |
| D-43 | ENTSCHIEDEN | Arbeit und Fähigkeiten | Arbeit wird zugewiesen, Aufgaben werden autonom gewählt. Die Auswahl berücksichtigt Eignung, Verfügbarkeit, Entfernung, Material, Bedürfnisse und Priorität. Fähigkeiten wachsen durch tatsächliche Tätigkeit. Es gibt keine künstliche maximale Erfahrungsgrenze. |
| D-44 | ENTSCHIEDEN | Ressourcen und Produktion | Waren existieren physisch an konkreten Orten in konkreten Mengen. Ein globales Inventar ist nur eine Auswertung, keine magische Lagerhalle. Transport erfolgt durch tatsächliche Transportaufgaben. Produktion benötigt Material, Werkzeuge, Räume, Arbeitskraft und passende Fähigkeiten. Verbrauch reduziert einen tatsächlichen Bestand. |
| D-45 | ENTSCHIEDEN | Wissen und Innovation | Globaler Wissenspool ohne Forschungsleiste. Menschen sammeln Erfahrungen durch Tätigkeit und Beobachtung. Mit wachsendem Wissen steigt die Wahrscheinlichkeit relevanter Entdeckungsereignisse. Menschen müssen Experimente durchführen können. Eine Entdeckung muss weitergegeben und erhalten werden. Wissen ist nicht gleich Herstellbarkeit. |
| D-46 | ENTSCHIEDEN | Gesellschaft und Vertrauen | Vertrauen ist relational und dauerhaft. Vertrauen zwischen zwei Menschen kann anders aussehen als das Vertrauen einer Bevölkerung in ihre Führung. Handlungen beeinflussen Vertrauen auch wenn der Spieler nicht unmittelbar davon erfährt. Gerüchte können falsch sein und trotzdem Konsequenzen auslösen. |
| D-47 | ENTSCHIEDEN | Militär und Sicherheit | Eine Armee entsteht nicht durch einen Menüschalter. Sie benötigt Menschen, Ausbildung, Waffen, Versorgung, Organisation, Finanzierung und gesellschaftliche Legitimität. Krieg ist ein logistischer, politischer und menschlicher Prozess, kein abstrakter Kampfwert. |
| D-48 | ENTSCHIEDEN | Rechtssystem | Option B. Traditionen, Machtverhältnisse und gewachsene gesellschaftliche Normen wirken als Einflussfaktoren, ersetzen aber nicht die gewählte institutionelle Grundstruktur. Die genaue Ausgestaltung der Rechtsprozesse wird später über tatsächliche Institutionen, Zuständigkeiten und Verfahren festgelegt. |
| D-49 | ENTSCHIEDEN | Technische Architektur | Defold für Rendering, Eingabe, UI, Assets und Plattformintegration. Gemeinsamer nativer C/C++-Kern. WebAssembly für Browser, Native Integration für Android, Desktop als zusätzliches Ziel. Hybrid-Speicherung: lokal auf der Plattform, optionale Cloud-Synchronisierung. Konflikte werden erkannt und behandelt, niemals blind zusammengeführt. Feste Ticks, reproduzierbare RNG, stabile Reihenfolge und kanonische Speicherung. |
| D-50 | ENTSCHIEDEN | 12 Simulationsphasen | 12 deterministische Phasen je Welt-Tick mit fester Reihenfolge: 1) Zeit und Umwelteinflüsse, 2) Bedürfnisse und Gesundheit, 3) Wahrnehmung und Wissen, 4) Soziale Beziehungen, 5) Planung und Prioritäten, 6) Aufgabenvergabe, 7) Bewegung und Logistik, 8) Arbeit und Produktion, 9) Handel und Verteilung, 10) Wissen und Innovation, 11) Institutionen und Konflikte, 12) Konsolidierung. Die Phasen sind eine deterministische Ausführungsordnung, keine zwölf getrennten Spielsysteme. |
| D-51 | ENTSCHIEDEN | Zustandsänderungen | Änderungen werden über validierte Befehle ausgeführt. |
| D-52 | ENTSCHIEDEN | Ereignisse als Folgen | Ereignisse sind Folgen von Zustandsänderungen und können neue Befehle auslösen. |
| D-53 | ENTSCHIEDEN | Zufall | Getrennte deterministische RNG-Ströme für Weltbereiche und Systeme. |
| D-54 | ENTSCHIEDEN | Zeit und Kalender | Ein einheitlicher Weltkalender. Keine getrennten Zeitachsen für Subsysteme. |
| D-55 | ENTSCHIEDEN | Gruppen | Gruppen sind dynamische Zugehörigkeiten, keine Ersatzbevölkerung. Gruppen ergänzen Menschen, sie ersetzen sie nicht. |
| D-56 | ENTSCHIEDEN | Migration | Menschen wechseln physisch ihren Aufenthaltsort. Bevölkerungszahlen werden nicht teleportiert. |
| D-57 | ENTSCHIEDEN | Familien | Beziehungen, Partnerschaften und Generationen sind langfristige Weltzustände. |
| D-58 | ENTSCHIEDEN | Fraktionen | Fraktionen sind aus Menschen und Institutionen gebildet, nicht eigenständige Cheat-Entitäten. |
| D-59 | ENTSCHIEDEN | Krieg | Krieg ist ein logistischer, politischer und menschlicher Prozess, kein abstrakter Kampfwert. |
| D-60 | ENTSCHIEDEN | Speichern | Weltzustand und notwendige Simulationsinformationen werden versioniert und reproduzierbar gespeichert. |
| D-61 | ENTSCHIEDEN | Modding | Datengetriebene Inhalte zuerst. Erweiterbarkeit darf den Simulationskern nicht destabilisieren. |
| D-62 | ENTSCHIEDEN | Entwicklungsreihenfolge | 1) Simulationsvertrag: Zeit, Befehle, Ereignisse, RNG, deterministische Reihenfolge, Speichern und Wiederherstellen. 2) Lebendige Bevölkerung: Individuen, Kohorten, Bedürfnisse, Arbeit, Fähigkeiten, verlustfreier Übergang zwischen Darstellungsformen. 3) Geschlossene Produktionskette: Sammeln → Transportieren → Lagern → Verarbeiten → Verbrauch. Ohne künstliche Güter. 4) Selbstorganisierte Gesellschaft: Aufgabenverteilung, Ausbildung, Beziehungen, Gruppen, Familien, Migration. 5) Wissensentwicklung: Lernen, Experimente, Entdeckungen, Verbreitung, tatsächliche Herstellbarkeit. 6) Institutionen und Konflikte: Eigentum, Recht, Handel, Sicherheit, Militär, Diplomatie. 7) Skalierung: 1.000, 10.000, 50.000, 100.000+ Einwohner mit messbarer Performance und identischen Regeln. |
| D-63 | ENTSCHIEDEN | Nicht gebaut werden soll | Keine Forschungs-Punkte des Spielers. Keine globale magische Lagerhaltung. Keine NPCs, die nur als Menüeinträge existieren. Keine Gebäude ohne Bauleistung. Keine Produktion ohne tatsächliche Voraussetzungen. Keine globale Vertrauens- oder Rufzahl als Ersatz für soziale Beziehungen. Keine Fraktionen mit Sonderregeln. Keine getrennte Simulationslogik für sichtbare und unsichtbare Bewohner. Keine erfundenen Simulationsgrenzen für Benchmarks. Keine Engine- oder Plattformabhängigkeit im maßgeblichen Weltzustand. |
| D-64 | ENTSCHIEDEN | Zentrale Architekturregel | Jedes System verändert dieselbe Welt. Unterschiede entstehen durch Perspektive, Detailgrad und Berechnungsaufwand, niemals durch unterschiedliche Wahrheiten. |

D-34 ist ENTSCHIEDEN. Die Abnahmekriterien in native-engine.md und testing-strategy.md müssen mit tatsächlichen Build-/Runtime-Belegen bestanden werden, damit der Stack als produktionsreif gilt. Bei einem Scheitern wird der Stack-Vorschlag neu bewertet, nicht durch weitere Features kaschiert.
