# Offene Entscheidungen

Statusvokabular nach D-27. `VORGESCHLAGEN` blockiert nur das Feature, das die Entscheidung braucht (AGENTS.md Regel 10); der Rest bleibt baubar.

## Beim Nutzer

| ID | Punkt | Ort | Beleg | Vorschlag | Status |
|---|---|---|---|---|---|
| V-34 | Der Rationspfad wird vom Paritätsvektor nicht erreicht | `simcore/src/world_citizens.c:191` (`citizen_ration_milli` im Essenspfad) | Eine Halbierung erzeugte denselben Ergebnis-Hash; der Golden-Check meldete „Kernaenderung ohne Wirkung" | Vektor um eine Essensstation erweitern (dann `make parity` und `make golden`, neuer Belegstand) oder als bekannte Lücke führen | VORGESCHLAGEN |
| V-35 | `make redteam` ist nicht Teil von Preflight oder Commit-Pflicht | `Makefile`, `scripts/redteam.py` | Laufzeit Minuten (Worktree, Build, 16 Mutationsfälle); Preflight prüft Form und Identität in Sekunden | In die lokale Commit-Routine aufnehmen oder als eigenständigen Lauf behalten | VORGESCHLAGEN |
| V-36 | `--strict` in `preflight.py` ist ein toter Parameter | `scripts/preflight.py`, `scripts/preflight.ps1` | Warnungen blocken seit `df8dc75` immer; der Schalter ändert nichts mehr, `preflight.ps1` reicht ihn weiter | Entfernen samt Anpassung von `preflight.ps1` oder als Kompatibilitätsplatzhalter stehen lassen | VORGESCHLAGEN |
| V-37 | Vier RTS-Batches aus dem entfernten Konzept sind nirgends mehr geführt | entferntes `rts-ui-concept.md`, Batch 3–6 | [Changelog 2026-11-28](../changelog/2026-11-28-zyklen-21-41.md) nennt Read-Views je Raum, fehlenden Fenstermanager und die Gelände-Sonderprüfung als offen | Als eigenes Paket führen oder streichen: (3) Bevölkerung und Arbeit mit Ursachen bei ausbleibender Produktion, (4) Wirtschaft mit Lagerkapazität, Transporten und Engpässen als Kette, (5) andockbare Panels statt Fenstermanager, (6) Geländeübergänge, Silhouetten, Kontrast und Regressionen | VORGESCHLAGEN |

## Bereits vorgeschlagen, an anderer Stelle geführt

- **V-31, V-32, V-33** — Sichtweite je Zoomstufe, Weltkarte als Datensatz oder Feld, Kamera folgt Bürgern oder Baufläche: [referenz-songs-of-syx](../01-vision/referenz-songs-of-syx.md).
- **D-90** — Architekturbewertung, Status `VORGESCHLAGEN`, noch nicht im [Entscheidungsregister](decision-register.md): [adr-90](adr-90-architektur-bewertung.md).

## Entschieden und nicht offen

Der Host ist mit D-71 entschieden (Raylib 5.5, Desktop), die Kohortenfrage mit D-35, der MVP-Maßstab mit D-29. Was dort offen bleibt, ist die Abnahme: Android und Browser haben keinen Build. Ein neues Gate für sie wird erst wieder eine Entscheidung, wenn ein konkretes Ziel, ein Gerät und ein Belegweg feststehen.
