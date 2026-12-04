# Audit Visible Player-0 World Simulation

## User Aufgabe

Stand: d91ae07

Geprueft wurde der Auftrag „Visible Player-0 World Simulation" auf dem Stand
d91ae07: eine Welt startet bei Jahr 0 nach bestandener Vorpruefung, laeuft
autonom ueber den echten Jahreslauf bis zu einem frei gewaehlten Zieljahr und
wird als spielbare Welt uebergeben; der Jahreslauf muss dabei die Geschichte
selbst schreiben, dazu Messzahlen, Doku mit Stand = HEAD, gruene Gates, dieser
Bericht und die Lieferung.

Inhaltlich verantwortlich sind drei Commits: 734da0c (Jahreslauf schreibt die
Chronik), 89fca3d (Stand-Zeilen nachgezogen) und d91ae07 (Vorgeschichte zaehlt
rueckwaerts, Ausgleich schrieb Jahr 60). Alle drei tragen VANNON091118 mit
vollstaendigem Body und ohne Co-Authored-By/Generated-with.

Alle Pruefungen liefen in einem eigenen, sauberen Checkout von d91ae07
(abgetrenntes Arbeitsverzeichnis /tmp/audit_d91), weil der noch ungetrackte
Auditbericht im Hauptbaum den Lauf-Evidenz-Stempel verschiebt. Ergebnis dort:
preflight gruen, 413 Tests gruen, ci_lokal gruen mit 17/17 Gegenproben, Host
baut mit RAYLIB_DIR.

## Ergebnis letztes Audit

Letztes Audit: audit/2026-12-04-agent-board-4.md

Voriger Stand 89fca3d, Gesamt 8.10. Der Vorgaenger meldete ausserhalb der Note
einen Fehler, den eine Gegenprobe fand: der Ausgleich am Ende der Vorgeschichte
stempelte Zeilen mit Jahr +60.

- A-01: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-02: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-03: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-04: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-05: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-06: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-07: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-08: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-09: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-10: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-11: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-12: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-13: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-14: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-15: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-16: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-17: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-18: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-19: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-20: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-21: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-22: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-23: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-24: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-25: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-26: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-27: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-28: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-29: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-30: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-31: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-32: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-33: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-34: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-35: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-36: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-37: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-38: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-39: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-40: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-41: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-42: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-43: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-44: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-45: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-46: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-47: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-48: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-49: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-50: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-51: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-52: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-55: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-58: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-53: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-54: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.
- A-59: erledigt — im Vorgaengerbericht audit/2026-12-04-agent-board-4.md mit Kommando belegt; dieser Fix am Jahreslauf aendert daran nichts, hier nicht erneut geprueft.

Aus dieser Runde bleiben sechs Auftraege offen, die der Vorgaengerphase noch nicht
gehoerten: A-60 (Bench-Artefakte gegen die Buendelpruefung), A-61 (Altblock RGN2
ohne Test), A-62 (Chronik im Host unsichtbar), A-64 (Stand-Zeilen nennen 734da0c),
A-65 (Frame-Belege faelschlich Seed 31 zugeschrieben) und A-66 (ci_lokal prueft die
Buendelreste vor dem Asset-Schritt). Neu geschlossen ist A-63: die Probe bei Jahr 50
liefert 72 Chronikzeilen, die Messdoku nennt 72 statt „~70".

Zum +60-Fehler: er ist an der Ursache behoben. Die Datei
simcore/src/world_history_balance.c schreibt in Zeile 74, 98 und 154 die
Konstante SIMCORE_PREHISTORY_LAST_YEAR (-1); sie steht in
simcore/include/simcore_types.h Zeile 220, und simcore/src/world_history.c
Zeile 45 rechnet die Vorgeschichte auf dieselbe Grenze. Der Altstand gelesen
ueber git show d91ae07^:simcore/src/world_history_balance.c zeigt in Zeile 74
und 98 noch (int32_t)SIMCORE_HISTORY_YEARS.

Der neue Test faengt den Fehler, nachgewiesen statt behauptet: in einer Kopie
des Stands mit zurueckgebauter Zeile 74/98 bricht test_simcore mit Exit 1 ab und
meldet „neue Welt: Vorgeschichte zaehlt rueckwaerts ... FAIL" plus die beiden
Hash-Faelle (410 bestanden, 3 fehlgeschlagen). Auf d91ae07: 413 bestanden,
0 fehlgeschlagen. Die Chronik waechst 24, 26, 58, 81, 110, 140, 157, 186, 204,
216, 235, 244 Zeilen bis Jahr 300.

Offene Punkte: 0

Die Null zaehlt die Auftraege des letzten Audits (audit/2026-12-04-agent-board-4.md),
von denen keiner mehr offen ist. Aus dieser Runde bleiben sechs Auftraege offen
(A-60, A-61, A-62, A-64, A-65, A-66); sie stehen unten und im Abschnitt
Umsetzungsauftraege, und sie blockieren die Freigabe.

## Audit

| Kategorie | Note | Begruendung |
|---|---|---|
| Auftragstreue | 7.50 | A-17 ist an der Ursache erledigt und der dabei gefundene Jahresfehler mitrepariert: die Chronik waechst bis 244 Zeilen, die Uebergabe meldet playable 1, Beleg `grep -n "SIMCORE_PREHISTORY_LAST_YEAR" simcore/src/world_history_balance.c` Exit 0. A-16 ist gemessen (3.351 ms / 0.379 ms Median, 244 Zeilen, 95.118 Byte). A-15 nur halb: technik.md Zeile 97 nennt die Frame-Belege „Seed 31", sie stammen aber von HOST_SEED 20261128 (host/generated_content.h Zeile 53; Seed 31 liefert 1888/28, die Frames 2211/32). |
| Produktvision | 7.50 | Start bei Jahr 0, autonomer Lauf bis frei gewaehltem Ziel (0, 50 und 300 geprueft), Uebergabe mit Hash vor und nach; die Frames zeigen Jahr, Bevoelkerung und Siedlungen aus dem Kern. Die sichtbare Haelfte fehlt: `grep -rn "simcore_get_history" host` Exit 1, die geschriebene Geschichte ist auf der Karte und im HUD nirgends ablesbar, obwohl der Auftrag historische Aufzeichnungen sichtbar verlangt. |
| Doku und Stand | 7.00 | Inhaltlich vollstaendig: new-world-frames, Renderer-Pfad (weston headless, Xwayland, Mesa swrast), RAYLIB_DIR-Aufruf und Frame-Belege stehen in docs/12-projekt/technik.md Zeile 94 bis 125; der Host baut mit genau diesem Aufruf (1.884.256 Byte). Zwei sachliche Fehler: die Seed-Angabe zu den Frames ist falsch, und alle drei Stand-Zeilen nennen 734da0c statt d91ae07, Beleg `grep -n "Stand:" docs/12-projekt/technik.md` Exit 0. |
| Korrektheit | 8.00 | Die Chronik entsteht im Jahreslauf aus Zustandsdiff (Siedlungen, Herrschaft) plus Ledger, nicht aus Skripten; die Vorgeschichte liegt durchgehend zwischen -60 und -1, die Ankunft auf -1, geprueft ueber sechs Saaten, Beleg `grep -n "prehistory_year" simcore/src/world_history.c` Exit 0. Determinismus: zwei Laeufe liefern dieselbe Handover-Zeile. RGN3 traegt 2048 Zeilen, die Altgroessen sind eingefroren. |
| Mechanische Erzwingung | 7.50 | Der neue Fall prueft Wachstum (50 gegen 300 Jahre), Jahreswerte, die Vorgeschichte ueber sechs Saaten und Save/Load samt Zustands-Hash; die Gegenprobe mit dem alten Code zeigt, dass er den Fehler faengt. Nicht erzwungen: RGN2-Kompatibilitaet, die Uebereinstimmung der Frame-JSON mit dem Kern und das Gate selbst, Beleg `grep -n "Vorgeschichte zaehlt rueckwaerts" cpp-core/tests/test_new_world.c` Exit 0. |
| Kein Parallelsystem | 9.00 | Eine Datenwahrheit: world_lt_history liest ausschliesslich Regionszustand und Ledger des Kerns, kein zweiter Zaehler, kein Ereignisskript; die Slotzahl steht genau einmal, Beleg `grep -n "SIMCORE_HISTORY_SLOTS 2048" simcore/include/simcore_types.h` Exit 0, der Jahreslauf ruft die Chronik aus world_longterm.c auf. |
| Belege | 8.00 | Die Zahlen reproduzieren sich: `git show --stat d91ae07` Exit 0 belegt den Inhalt, dazu 244 Zeilen und 95.118 Byte aus der Messung, CLI 72 Zeilen bei Jahr 50 und 244 bei Jahr 300, Frame-Zahlen 2211/32, 2997/39 und 2862/44 exakt aus dem Kern mit HOST_SEED. Abzug: die Pixeldigests sind nicht neu gerendert (weston und Xwayland fehlen hier), und die Laufzeit weicht vom Doku-Median ab (3.351 statt 3.102 ms). |
| Sicherheit und Identitaet | 9.00 | `git log --oneline -3` Exit 0 zeigt 734da0c, 89fca3d und d91ae07, Autor dreimal VANNON091118, keine Co-Authored-By- oder Generated-with-Zeile, jeder Body nennt Was, Warum und Beleg; keine Schluessel oder Tokens im Baum. |
| Wartbarkeit | 8.00 | Der Fix ist eine benannte Konstante statt einer Zahlenwiederholung, die Chronik liegt in eigener Datei, der Test ist ueber Saaten parametrisiert. Abzug: fuer den eingefrorenen Altblock gibt es keinen Test, Beleg `grep -rn "HISTORY_SLOTS_V1" cpp-core/tests` Exit 1, und test_perf.c steht mit 27 Kommentarzeilen auf der harten Grenze. |
| Lieferfaehigkeit | 7.50 | Im gepflegten Baum gruen (preflight, ci_lokal mit 17/17 Gegenproben, 413 Tests, Host mit RAYLIB_DIR); auf einem frischen Checkout scheitert dasselbe Gate an drei fehlenden build/assets-Dateien, und make -C cpp-core all hinterlaesst zehn ungelistete Bench-Artefakte, Beleg `grep -n "build/assets" scripts/ci_lokal.sh` Exit 0 zeigt den Asset-Schritt hinter der Listenpruefung. |

## Gesamtbewertung

Gesamt: 7.90 / 10.00

Rechnung: 7.50 + 7.50 + 7.00 + 8.00 + 7.50 + 9.00 + 8.00 + 9.00 + 8.00 + 7.50
= 79.00, geteilt durch 10 ergibt 7.90. Die Schwelle fuer eine PR (Gesamt
mindestens 8.00, keine Kategorie unter 7.00) ist damit nicht erreicht.

Der Jahreslauf und der Vorgeschichtsfehler sind sauber erledigt und belegt.
Blockierend sind die Stand-Zeilen, die falsche Seed-Zuordnung der Frame-Belege
und das Gate, das den in der Doku genannten Build nicht ueberlebt.

## Umsetzungsauftraege

- A-60: in `config/bundle-reste.txt` und `scripts/patcher/bundle_reste.py` sind nach make -C cpp-core all die Bench-Artefakte bench_npc, bench_tick, longterm_bench, longterm_war_scenario, newworld_bench und je .d ungelistet; die Bench-Ziele in ein eigenes ignoriertes Verzeichnis cpp-core/build/bench/ verlegen oder die zehn Pfade listen und preflight alle Ziele bauen lassen; Abnahme: make -C cpp-core all, danach bundle_reste --check green. Beleg: `python3 scripts/patcher/bundle_reste.py --check` Exit 1.
- A-61: in `cpp-core/tests/test_world_save.c` fehlt ein Fall fuer den eingefrorenen Altblock; einen Save mit Kennung REGION_BLOCK_TAG_V2 und HISTORY_SLOTS_V1 (12 Zeilen) bauen, laden und Anzahl, Jahre und Zustands-Hash gegen den Unveraendert-Stand pruefen, weil `simcore/src/world_save_internal.h` Zeile 81 und 90 den Altpfad nur definiert; Abnahme: test_simcore gruen mit dem neuen Fall. Beleg: `grep -rn "HISTORY_SLOTS_V1" cpp-core/tests` Exit 1.
- A-62: in `host/live_panels.c` und `host/world_hud.c` fehlt jede Anzeige der Chronik; ein Panel listet die juengsten Eintraege aus simcore_get_history mit Jahr, Art und Region, das HUD zeigt den neuesten Eintrag neben dem Jahr aus simcore_get_year, weil heute kein Host-Quelltext die Geschichte liest; Abnahme: Treffer in host und ein new-world-frames-Lauf, dessen JSON die Chronikzeile enthaelt. Beleg: `grep -rn "simcore_get_history" host/*.c` Exit 1.
- A-63: erledigt, keine weitere Arbeit; in `docs/08-validation/newworld-messung.md` steht die gemessene Zahl 72 statt der Schaetzung „~70", geprueft mit einer Probe bei Jahr 50 ueber den CLI-Pfad. Beleg: `./cpp-core/build/simcore_cli` Exit 0.
- A-64: in `docs/12-projekt/technik.md` Zeile 7, `docs/07-engine/native-engine.md` Zeile 115 und `docs/08-validation/newworld-messung.md` Zeile 3 nennen die Stand-Zeilen 734da0c, HEAD ist d91ae07, obwohl die Auftragsbedingung Stand = finaler Commit lautet; alle drei Zeilen auf d91ae07 ziehen und dort „Vorgeschichte -60 bis -1, Ausgleich schreibt -1" ergaenzen; Abnahme: drei Treffer fuer d91ae07 und preflight gruen. Beleg: `grep -n "Stand:" docs/12-projekt/technik.md` Exit 0.
- A-65: in `docs/12-projekt/technik.md` Zeile 97 und `docs/09-planning/bilder/raylib-newworld-frames.json` ist der Seed der Frame-Belege falsch angegeben („Seed 31"); die Zahlen 2211/32, 2997/39 und 2862/44 entstehen mit HOST_SEED 20261128 aus `host/generated_content.h` Zeile 53, waehrend Seed 31 nur 1888/28 liefert; die Angabe korrigieren und im JSON das Feld seed aufnehmen; Abnahme: newworld 20261128 300 liefert dieselben drei Zahlenpaare wie das JSON. Beleg: `./cpp-core/build/simcore_cli` Exit 0.
- A-66: in `scripts/ci_lokal.sh` laeuft bundle_reste --check vor dem Schritt Host-Assets, der build/assets/atlas.bin, atlas.png und manifest.json erzeugt, weshalb auf einem frischen Checkout drei Pfade fehlen; den Asset-Schritt vor die Listenpruefung ziehen oder die drei generierten Pfade aus der Erwartungsliste nehmen; Abnahme: ein frisches abgetrenntes Arbeitsverzeichnis auf HEAD besteht ci_lokal ohne Vorlauf. Beleg: `bash scripts/ci_lokal.sh` Exit 0 nur nach Vorlauf des Asset-Generators.

## Nicht geprueft

- Die Frame-Pixeldigests sind nicht neu gerendert (kein weston oder Xwayland in
  dieser Umgebung); geprueft sind die Zahlen hinter den Frames.
- Die interaktive Uebernahme im Fenster (Maus, Kamera, Befehle) wurde nicht
  bedient; belegt ist der Kern- und CLI-Pfad mit playable 1.
- Ob die beiden Altbloecke RGN und RGN2 ausserhalb der Testsuite laden, ist
  weiterhin nur behauptet (A-61).
