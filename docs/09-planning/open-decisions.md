# Offene Entscheidungen

Statusvokabular nach D-27. `VORGESCHLAGEN` blockiert nur das Feature, das die Entscheidung braucht (AGENTS.md Regel 10); der Rest bleibt baubar.

## Beim Nutzer

| ID | Punkt | Ort | Beleg | Vorschlag | Status |
|---|---|---|---|---|---|
| V-34 | Der Rationspfad wird vom Paritätsvektor nicht erreicht | `simcore/src/world_citizens.c:191` (`citizen_ration_milli` im Essenspfad) | Eine Halbierung erzeugte denselben Ergebnis-Hash; der Golden-Check meldete „Kernaenderung ohne Wirkung" | Vektor um eine Essensstation erweitern (dann `make parity` und `make golden`, neuer Belegstand) oder als bekannte Lücke führen | VORGESCHLAGEN |
| V-35 | `make redteam` ist nicht Teil von Preflight oder Commit-Pflicht | `Makefile`, `scripts/redteam.py` | Laufzeit Minuten (Worktree, Build, 16 Mutationsfälle); Preflight prüft Form und Identität in Sekunden | In die lokale Commit-Routine aufnehmen oder als eigenständigen Lauf behalten | VORGESCHLAGEN |
| V-36 | `--strict` in `preflight.py` ist ein toter Parameter | `scripts/preflight.py`, `scripts/preflight.ps1` | Warnungen blocken seit `df8dc75` immer; der Schalter ändert nichts mehr, `preflight.ps1` reicht ihn weiter | Entfernen samt Anpassung von `preflight.ps1` oder als Kompatibilitätsplatzhalter stehen lassen | VORGESCHLAGEN |
| V-37 | Vier RTS-Batches aus dem entfernten Konzept sind nirgends mehr geführt | entferntes `rts-ui-concept.md`, Batch 3–6 | [Changelog 2026-11-28](../changelog/2026-11-28-zyklen-21-41.md) nennt Read-Views je Raum, fehlenden Fenstermanager und die Gelände-Sonderprüfung als offen | Als eigenes Paket führen oder streichen: (3) Bevölkerung und Arbeit mit Ursachen bei ausbleibender Produktion, (4) Wirtschaft mit Lagerkapazität, Transporten und Engpässen als Kette, (5) andockbare Panels statt Fenstermanager, (6) Geländeübergänge, Silhouetten, Kontrast und Regressionen | VORGESCHLAGEN |
| V-38 | Fehlererfassung im Desktop-Host braucht Anbieter, DSN und Opt-in | [Fehlererfassung im Desktop-Host](../07-engine/online-services.md#fehlererfassung-im-desktop-host), Host-Build | Katalogabfrage am 01.12.2026 ergab keine Empfehlung; Sentry ist der einzige gelistete Dienst mit offiziellem C/C++-SDK (`sentry-native`), ohne DSN kein Netzverkehr | Eigener Beschluss vor dem ersten Playtest-Build: statisch gebunden, `SENTRY_DSN` nur im Release, ausdrückliches Opt-in, `breakpad`/`inproc` statt `crashpad` (kein zweites Programm neben der EXE) | VORGESCHLAGEN |
| V-39 | Signatur der Windows-Binary | [Release-Plan](release-binary-plan.md) R9 | Es gibt keine Signatur; ein unbekannter, unsignierter Download läuft in die SmartScreen-Warnung | Zertifikat kaufen (Kosten, Identitätsprüfung, Zeitstempel) oder Verzicht mit benanntem Restrisiko im Release-Text | VORGESCHLAGEN |
| V-40 | Auslieferungsform und Kanal der Build-Version | [Release-Plan](release-binary-plan.md) R8, R12 | Der Build erzeugt nur `host/build/where-we-are-host.exe`; es gibt weder Installationsroutine noch Ablageort für ein Paket | Inno-Setup-Installer plus portables ZIP, veröffentlicht als GitHub-Release am Repository; MSIX/Store erst mit eigenem Bedarf | VORGESCHLAGEN |
| V-41 | Lizenz des eigenen Codes | Repository-Wurzel, [Release-Plan](release-binary-plan.md) R6 | Es gibt keine `LICENSE`; ohne Lizenz darf nichts verteilt werden, und `README.md` sagt dazu nichts | Lizenz wählen (z. B. MIT oder proprietär „alle Rechte vorbehalten“) und in `LICENSE` festhalten; Quellen bleiben ohne Veröffentlichungsabsicht | VORGESCHLAGEN |
| V-42 | Spielstand einer neueren Version | [Release-Plan](release-binary-plan.md) R13, `simcore_load` | Der Loader liest v6–v15 und meldet eine unbekannte Version als beschädigt | Abweisen mit klarer Meldung, Datei unangetastet lassen, vor dem ersten Save einer neuen Version ein Backup anlegen | VORGESCHLAGEN |
| V-43 | Monatslänge: 7-Tage-Monat gegen 30-Tage-Monat | `host/world_hud.c`, `host/playthrough_evidence.c`, [Longturn-Lauf](../05-simulation/longturn-run.md) | Der Nutzer nennt „1 Monat = 24h x 7“; die Jahresformel 12 x 30 verlangt 30 Tage, HUD und Beleg rechnen mit 30 Tagen | 30-Tage-Monat beibehalten (Jahresformel, Kalenderbeleg) oder auf 7-Tage-Monate mit Wochenanzeige umstellen; die Entscheidung blockiert nur die Monatsanzeige | VORGESCHLAGEN |

## Bereits vorgeschlagen, an anderer Stelle geführt

- **V-31, V-32, V-33** — Sichtweite je Zoomstufe, Weltkarte als Datensatz oder Feld, Kamera folgt Bürgern oder Baufläche: [referenz-songs-of-syx](../01-vision/referenz-songs-of-syx.md).
- **D-90** — Architekturbewertung, Status `VORGESCHLAGEN`, noch nicht im [Entscheidungsregister](decision-register.md): [adr-90](adr-90-architektur-bewertung.md).

## Entschieden und nicht offen

Der Host ist mit D-71 entschieden (Raylib 5.5, Desktop), die Kohortenfrage mit D-35, der MVP-Maßstab mit D-29. Was dort offen bleibt, ist die Abnahme: Android und Browser haben keinen Build. Ein neues Gate für sie wird erst wieder eine Entscheidung, wenn ein konkretes Ziel, ein Gerät und ein Belegweg feststehen.
