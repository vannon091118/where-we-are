# UX-Playtest

Die Reisen gegen den Raylib-Host plus Bildmatrix, Schritt für Schritt
geprüft. Der Lauf
spielt die Aktionen, die ein Spieler auslöst (Person wählen, Arbeit zuweisen,
Raum bauen, Panel öffnen, zoomen, speichern), und prüft nach jeder Reise die
Beleg-JSONs und die Bildmatrix. Er ist kein Screenshot-Vergleich, sondern eine
Kette aus Aktion und Assertion — das Gegenstück zu einem Playwright-Lauf für
ein Fenster ohne DOM.

Aufruf: `make ux-playtest` oder `python scripts/verify_ux.py [--only start,bau]`.
`--list` zeigt die Reisen.

## Raylib 5.5 bauen

Die Quelle liegt gepinnt in `build/vendor/raylib-5.5` (Build-Material, nicht
versioniert; `scripts/fetch_raylib.py` prüft den SHA-256 vor dem Entpacken).
Sauberer Bau und Host-Link:

    make -C build/vendor/raylib-5.5/src clean
    make -C build/vendor/raylib-5.5/src PLATFORM=PLATFORM_DESKTOP
    make -C host

Der Host linkt `libraylib.a` statisch. Ein Neubau der Bibliothek bei gleichem
Pin ändert den Host-Build nicht; er belegt nur, dass die Quelle vollständig ist.

## Reisen

| Reise | Aktion | Assertion |
|---|---|---|
| `start` | Welt öffnen, drei Kern-Commands, 194 Ticks, Kamera 100 %, Site wählen | `sameDisplayHash` true, `displayHash` = `hash`, `startHash` ≠ `hash` |
| `auswahl` | Person 2 anklicken, Werkzeug Arbeit, Site 1 (muss scheitern), Site 4 | `assigned`, `invalidWork.status` ≠ 0, `invalidWork.hashUnchanged` true, `clickPath` drei Schritte |
| `arbeit` | Site 4 zuweisen, Panel Rezepte, Rezept per Enter | `toWorkplace` ≠ 0, `panels.recipes` ≥ 1, `panels.recipeId` ≥ 1 |
| `bau` | Bauwerkzeug, drei Räume, erstes Feld erneut | `rooms` 3, `branchAfter` < `branchBefore`, `occupiedRetry` ≠ 0, `roofOrder.different` true |
| `zoom` | 20/45/100/450 % mit 20 Agenten | vier LOD-Stufen, `drawn` ≤ `visible` je Stufe |
| `speichern` | Slot 1/2 speichern und laden, Korruption, Abbruch, fehlender Slot, F5-Menü | 15 Flags true, Menübild 1920×1080 |
| `inject` | Echte Raylib-Events per `PlayAutomationEvent`: Taste, Mausrad, Mausposition, Pan | 10 Checks, `raylib` 5.5, keine Fehler |
| `flow` | Pause, Neustart und Beenden wirken im laufenden Host: P friert den Tick, P setzt fort, F2 setzt Tick 0, ESC beendet | 4 Checks, `ux-flow.json`, Exit 0 |
| `tasten` | E/R/ESC, Pfeile/Enter, F5/1–3/S/L, WASD, Mausrad ohne Fenster | 21 Bindungen OK, Zoom > 100 %, Pan in alle vier Richtungen |
| `live` | `--world-live` acht Sekunden laufen lassen (`scripts/verify_host_live.py`, auch `make host-live`) | läuft noch, kein früher Exit; kein Beleg im Bilder-Verzeichnis neu oder geändert |
| `playthrough` | `--playthrough`: 900 Frames, Aktionen E/R/Pfeil/Enter/Zoom/W/P/P/F2 | `playthrough.json`, 11 Bilder, Pause und Neustart belegt |
| `draw` | Kern-Draw-Liste gegen die Preview-Liste in Node | `DRAW-PARITAET PASS`, 9 Entscheidungen |
| `matrix` | Arbeit, Bau, Dach, Panels, Events, Agenten in drei Größen | 13 Bilder mit exakter Größe |

## Abdeckung und Grenzen

- **Abgedeckt:** Auswahl, Arbeitszuweisung mit sichtbarem Kernfehler, Bauen mit
  Kostenbuchung und belegter Stelle, Panels (Events, Rezepte), vier Zoomstufen
  mit LOD, Speichern/Laden inklusive Korruption, Abbruch und fehlendem Slot,
  die 21 Tastenbindungen (E, R, ESC, Pfeile, Enter, F5, 1–3, S, L, WASD,
  Mausrad), echte Raylib-Events (`--ux-inject`: `PlayAutomationEvent`
  schreibt in `CORE.Input`), die Wirkung von Pause (`P`: Tick bleibt steht),
  Neustart (`F2`: Tick 0) und Beenden (`ESC`: Exit 0) im laufenden Host
  (`--ux-flow`), Belege dafür, Draw-Parität und die Bildmatrix 480×270/960×540/1920×1080.
- **Tasten ohne Fenster:** `host_input` ist die Eingabe-Abstraktion. Im Fenster
  liest sie Raylib, im Tastencheck (`--ux-keys`) einen gesetzten Zustand. Die
  Handler (`host_live_panels_key`, `host_save_menu_key`,
  `host_world_view_input`) laufen unverändert; geprüft wird die Bindung und
  ihre Wirkung, nicht der Raylib-Event selbst. Ein Ausfall der
  Plattform-Event-Schicht wäre hier nicht sichtbar.
- **ESC im Flow-Test:** `PlayAutomationEvent` setzt `CORE.Input`, aber nicht
  `WindowShouldClose`; der Flow-Lauf beendet deshalb über den Loop (ESC setzt
  `quit`), nicht über das echte Fenster-Schließen. Der Exit-Code ist 0.
- **Kein Pixel-Vergleich:** Geprüft werden JSON-Werte, Hash-Gleichheit und
  Bildgrößen. Die Bilder selbst sind Belege für das Auge, kein Orakel.

## Zerstörungsfrei

Die Host-Läufe schreiben ihre Belege nach `docs/09-planning/bilder/`. Der
Playtest sichert dieses Verzeichnis vor dem Lauf und stellt jede geänderte
Datei danach zurück; die neu gerenderten Bilder liegen in
`build/ux-playtest/shots`, der Bericht in `build/ux-playtest/report.json`.
Damit hinterlässt ein Lauf auf einer Nicht-Referenzmaschine keinen schmutzigen
Baum.

## Letzte Läufe

01.12.2026: Raylib 5.5 sauber aus Quellen gebaut (`libraylib.a` neu, Host
gelinkt), **8 Reisen, 0 Fehler, 21/21 Tastenbindungen**, 18 Belegdateien neu
gerendert und zurückgestellt. Beleg: `docs/09-planning/bilder/ux-keys.json`,
`build/ux-playtest/report.json` und der Ausgabestatus von `make ux-playtest`.

01.12.2026, nur die neuen Reisen: `python scripts/verify_ux.py --only flow`
und `--only live` laufen je grün (1 Reise, 0 Fehler). `--ux-flow` meldet
`UX-FLOW PASS 4/4` (Pause 2→2, Weiter 6, F2 0, ESC 40) und schreibt
`docs/09-planning/bilder/ux-flow.json` mit `fehler: 0`; `verify_host_live.py`
meldet `HOST-LIVE PASS (8 s ohne Abbruch, kein Beleg geschrieben)`. Der Sammellauf vom 01.12.2026 meldet **13 Reisen, 0 Fehler**
(`build/ux-playtest/report.json`). Die 13 sind die acht Reisen des Sammellaufs,
die zwei neuen (`flow`, `live`) sowie `playthrough`, `draw` und `matrix`.
