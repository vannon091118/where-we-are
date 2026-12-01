# Online-Dienste und Hosting

**Status: Entwurf — Phase 6+ (nicht für Gate 0 relevant).** D-71 ist entschieden, deckt aber keine Online-Dienste ab: Cloud-Konkretes wird erst mit einem konkreten Feature beschlossen. Cloudflare Pages/Workers/D1/R2/KV bleiben deshalb Vorschläge, nicht Beschluss.

Dieser Abschnitt beschreibt optionale Cloud-Erweiterungen, die erst nach Gate 0 und einem erfolgreichen lokalen Build relevant werden. Für Gate 0 sind keine Online-Dienste erforderlich.

Die Simulation läuft vollständig lokal auf Android und im Browser. Kein Server-Tick, keine per-NPC-Aufrufe, keine Pflichtanmeldung. Neues Leben, Spielen, Speichern, Laden und Replay funktionieren ohne Netzwerk. Cloud-Ausfall, abgelaufene Anmeldung oder erschöpfte Quotas dürfen lokale Spielstände nicht sperren, löschen oder verändern.

Die Cloud transportiert später höchstens versionierte Spielstände, Replay-Segmente und klar abgegrenzte Community-Daten. Sie ist weder Simulations-Owner noch Quelle der Spielwahrheit.

## Vorgesehene Dienste

| Dienst | Aufgabe | Einsatzbedingung |
|---|---|---|
| Cloudflare Pages | Statische HTML5-Ausgabe, Website und Dokumentation | Sobald ein echter Browser-Build existiert |
| Cloudflare Workers | Kleine API für Upload/Download, Rechteprüfung, Revisionen und Metadaten | Nur wenn ein konkretes Online-Feature es benötigt |
| D1 | Relationale Metadaten wie Konto-/Save-Index, Revisionen und Rechte | Erst mit tatsächlichem Account-/Sync-Vertrag |
| R2 | Größere unveränderliche Save-Objekte, Backups oder Exporte | Wenn Größe und Zugriffsmuster Objekt-Speicher rechtfertigen |
| KV | Cache und selten geänderte Lookup-Daten | Nicht als Live-Simulationsspeicher oder häufig aktualisierte Welt-Datenbank |
| Durable Objects | Später für Multiplayer-Sessions oder koordinierte Echtzeit-Zustände | Nicht für Singleplayer-Simulation oder einfache Save-Synchronisierung |

**Startkonfiguration:** Pages für statische Dateien, sonst nichts. Pages Functions sind Worker-Code und zählen zu den Workers-Limits. Ein einfacher statischer Browser-Build braucht keine Worker-API.

## Fehlererfassung im Desktop-Host

**Stand 01.12.2026 — Befund, keine Aktivierung.** Fünf Abfragen an den
Dienstkatalog der Gravity Index (Absturzmeldung für einen nativen C/C++-Client,
Fehlerverfolgung für einen Playtest-Build, „application monitoring and error
tracking“, „Sentry error monitoring crash reporting“, „error monitoring and
crash reporting SDK for a desktop application“) lieferten **keine Empfehlung**;
die Suche bedient diese Sparte nicht. Nur der Katalog selbst (`browse`,
Kategorie Monitoring) führt Sentry, Bugsnag, Rollbar, Raygun und Airbrake. Aus
einem fehlenden Vorschlag wird kein stillschweigender Beschluss.

Von diesen Anbietern nennt nur Sentry einen offiziellen C/C++-Client: das
`getsentry/sentry-native`-SDK, ein CMake-Projekt, offiziell für Windows (MSVC
und LLVM-MinGW) gebaut. Zwei Eigenschaften entscheiden für dieses Projekt:

- **Ohne DSN kein Netzverkehr.** Fehlt der DSN und ist `SENTRY_DSN` nicht
  gesetzt, sendet das SDK keine Ereignisse. Lokales Spielen bleibt unabhängig
  davon.
- **Der Windows-Standardbackend `crashpad` braucht ein zweites Programm neben
  der EXE** (`crashpad_handler`), der native Backend zusätzlich `sentry-crash`
  und `sentry-wer.dll`. Das kollidiert mit der Regel „keine Laufzeit-DLL neben
  der EXE“. Nur `breakpad` und `inproc` laufen im Prozess und schreiben den
  Absturz auf die Platte; gesendet wird beim nächsten Start.

Vor der ersten Zeile Integrationscode müssen ein Beschluss (V-38), ein
Release-Artefakt und ein Playtest stehen. Die Bedingungen sind: statisch
gebundenes SDK, ausdrückliches Opt-in im Startdialog, keine Spieldaten im
Ereignis, Absturzdateien im Benutzerverzeichnis und nie im Repository. Solange
das nicht gilt, bleibt die Fehlererfassung ein Vorschlag und ist nicht Teil des
Builds.

## Free-Tier-Rahmen

Recherche-Stand: 28.11.2026. Limits können sich ändern und sind vor Aktivierung erneut anhand der verlinkten offiziellen Dokumentation zu prüfen. Sie werden nicht als feste Annahmen in die Simulation eingebaut.

| Cloudflare-Dienst | Aktuell dokumentierter Free-Rahmen | Konsequenz für das Spiel |
|---|---|---|
| Pages | 500 Builds/Monat, 1 paralleler Build, 20 Minuten Build-Timeout; 20.000 Dateien und 25 MiB pro Datei. Statische Asset-Anfragen sind kostenlos und nicht kontingentiert. | Für Web-Auslieferung geeignet; Build-Anzahl und Bundle-Größe trotzdem kontrollieren. |
| Workers | 100.000 eingehende Requests/Tag, 10 ms CPU pro Aufruf, 128 MB Speicher, 50 Subrequests pro Aufruf und 6 gleichzeitige ausgehende Verbindungen. | Nur kleine, seltene API-Aufgaben. Keine Welt-Ticks, keine NPC-Simulation und keine großen Berechnungen. |
| D1 | Free: 5 Mio. gelesene Zeilen/Tag, 100.000 geschriebene Zeilen/Tag, 5 GB Gesamt-Storage, höchstens 10 Datenbanken pro Account und 500 MB je Datenbank. Paid: bis zu 10 GB je Datenbank; weitere Limits sind planabhängig. | Revisions- und Kontometadaten sparsam indizieren. Quota-Fehler dürfen lokale Saves nicht beeinflussen. |
| KV | 100.000 Reads/Tag, 1.000 Writes/Tag, 1 GB Speicher und 1.000 List-Requests/Tag. | Für Cache/Lookup, nicht für häufige Save- oder Simulationswrites. |
| R2 Standard | 10 GB-Monate Storage, 1 Mio. Class-A-Operationen und 10 Mio. Class-B-Operationen pro Monat im Free-Rahmen; kein Egress-Aufschlag. | Erst für echte Save-Objekte/Backups. Infrequent-Access ist nicht Teil dieses Free-Rahmens. |

Die Free-Quotas der Worker- und Datendienste sind getrennte Grenzen. Ein Pages-Request zu einer Function ist keine kostenlose statische Asset-Anfrage. Überschrittene Free-Limits können Anfragen ablehnen. Der Client muss diese Fehler sichtbar behandeln und den lokalen Zustand bewahren.

## Vercel-Abgrenzung

Vercel Hobby ist laut aktuellen Nutzungsbedingungen nur für persönliche oder nicht-kommerzielle Nutzung vorgesehen. Für ein Spiel, das später kommerzialisiert werden könnte, ist es deshalb keine belastbare kostenlose Basis. Die aktuellen Bedingungen sagen außerdem, dass Inhalte von Hobby- und Trial-Pro-Konten für das Training von KI-/Machine-Learning-Modellen genutzt werden können. Für private Quelltexte ist das ein zusätzlicher Grund, Vercel Hobby nicht als Build-/Hosting-Standard zu wählen. Cloudflare Pages ist für die statische Auslieferung die passendere Ausgangsoption; das ist keine Verpflichtung, sämtliche Cloudflare-Produkte einzusetzen.

## Synchronisierungsvertrag

Wenn Sync später umgesetzt wird, transportiert der Client vollständige, versionierte Artefakte:

- Save-ID, Welt-ID, Schema-Version, Revision, Prüfsumme, Länge und Erstellungs-/Elternrevision.
- Uploads sind idempotent und schreiben neue Revisionen, niemals still über eine andere Revision.
- Ein unveränderter Save darf auf ein zweites Gerät kopiert werden.
- Zwei offline weiterentwickelte Kopien werden zu getrennten Zweigen. Kein automatisches Merge und kein Last-Write-Wins.
- Ein Server prüft Identität, Rechte, Größe, Version, Prüfsumme und erwartete Elternrevision. Er simuliert die Welt nicht.
- Offline-Änderungen bleiben lokal und können später übertragen werden.
- Export/Import muss unabhängig von Cloud-Konten funktionieren.

Ein erfolgreicher HTTP-Upload allein beweist nicht, dass die Revision dauerhaft gespeichert oder für das richtige Konto sichtbar ist. Die Anwendung bestätigt Sync erst nach dem bestätigten Provider-Ergebnis und prüft beim Abruf die Integrität erneut.

## Sicherheits- und Kostenregeln

- Authentifizierung erst einführen, wenn ein konkretes Konto-/Sync-Feature feststeht. Keine eigene Passwort- oder Kryptografie-Implementierung.
- Geheimnisse bleiben in Server-Secrets, nie im Spielclient oder Repository.
- So wenig personenbezogene Daten wie möglich speichern; Retention und Löschung vor dem ersten Account-Feature festlegen.
- API-Aufrufe werden gebündelt, selten und begrenzt. Keine Tick-/NPC-/Event-Spam-Aufrufe.
- Payload-Größen, Rate-Limits, Revisionen und Berechtigungen serverseitig validieren.
- Bei Quota-/Netzfehlern fail-closed für den Cloud-Vorgang, aber fail-open für lokales Spielen.
- Vor produktiven Online-Funktionen Spend-Limits, Monitoring, Backup und Recovery festlegen.

## Nicht Teil von Phase 0

Keine Cloudflare-Accounts, Worker, Datenbanken, Auth, Domains oder Deployment-Konfiguration anlegen. Erst Engine-Prototyp, lokaler Save-Vertrag und Browser-Ausgabe. Jede Online-Funktion erhält später einen kleinen eigenen Auftrag mit Abnahmekriterien.

## Offizielle Referenzen

- [Cloudflare Pages Limits](https://developers.cloudflare.com/pages/platform/limits/)
- [Cloudflare Pages Functions Pricing](https://developers.cloudflare.com/pages/functions/pricing/)
- [Cloudflare Workers Limits](https://developers.cloudflare.com/workers/platform/limits/)
- [Cloudflare Workers Pricing](https://developers.cloudflare.com/workers/platform/pricing/)
- [Cloudflare D1 Pricing](https://developers.cloudflare.com/d1/platform/pricing/)
- [Cloudflare KV Limits](https://developers.cloudflare.com/kv/platform/limits/)
- [Cloudflare R2 Pricing](https://developers.cloudflare.com/r2/pricing/)
- [Sentry for Native](https://docs.sentry.io/platforms/native/)
- [Sentry: Data Source Name](https://docs.sentry.io/product/sentry-basics/dsn-explainer/)
- [Sentry Native: Backends](https://docs.sentry.io/platforms/native/configuration/backends/)
- [Vercel Terms of Service](https://vercel.com/legal/terms)
