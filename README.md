# where we are

Eine Siedlung ohne Ziel. Sie endet, wenn kein Bewohner mehr lebt. Bis dahin pflanzen Sie Kartoffeln.

Der Spieler ersetzt niemanden. Er setzt Räume, Prioritäten und Gesetze — er führt nicht den Arm des Holzfällers. Die Menschen arbeiten, hungern, ruhen und sterben von selbst. Die Welt war schon da, bevor Sie ankamen, und sie kümmert sich nicht um Ihren Fortschrittsbalken.

Niemand gewinnt hier. Das ist das Design. Eroberung ist Besatzung, kein Spielende. Hunger, einzelne Tote und verlorene Regionen beenden nichts.

## Was ist das

Ein Siedlungsaufbau, bei dem Sie indirekt führen. Fünf Leute starten mit einem Vorrat an Nahrung, einer Axt und dem Versprechen, dass ein Pflug erst entsteht, wenn Wissen, Schmied, Material und Arbeit zusammenkommen. Die Siedlung wächst oder stirbt, ohne dass Sie jeden Schritt befehligen.

## Wie es sich anfühlt

Sie schauen zu. Ein Rauchfang raucht noch. Der Rest ist Schweigen. Ein Bewohner kaut an einem leeren Brotsack. Das Feuer kehrt pünktlich zum Abendessen zurück. Das ist kein Bug, das ist der Wochenplan.

## Entwickeln

Die technischen Regeln — wie gebaut, getestet und vorgeprüft wird — stehen in `CLAUDE.md`. Die verbindliche Arbeitsreihenfolge steht in `AGENTS.md`. Dort finden Sie auch den Preflight, der vor jeder Änderung und vor jedem Commit laufen muss. Ein Lauf mit Warnung gilt nicht als bestanden.

**Kurzer Einstieg unter Windows:**

```bash
export PATH="$PWD/tools/w64devkit/bin:$PATH"
python scripts/fetch_raylib.py
make -C cpp-core all
make -C host
./host/build/where-we-are-host.exe
python scripts/preflight.py
```

## Versionierung

| Version | Bedeutung |
|---------|-----------|
| **0.0.1** (aktuell) | Pre-0.1: Desktop-Host, Gate 0–M4, kein vollständiger Spielbuild |
| **0.1.0** | Vollständiger Loop bis zum ersten Krieg inklusive Schlachten |
| 0.2.0+ | Erst nach 0.1.0 |

Eine Versionsänderung folgt dem erreichten Loop, sie ist keine Produktentscheidung.

## Was hier nicht steht

Technische Architektur, Simulationsverträge, Hotzone-Regeln und Owner-Zuständigkeiten leben in `CLAUDE.md` und `AGENTS.md`. Sie erscheinen hier nicht ein zweites Mal. Entscheidungen stehen im Register unter `docs/09-planning/decision-register.md`.
