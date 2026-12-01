# Determinismus

Der Zustand ist eine Funktion aus Seed, Inhaltversion, Regelversion und Command-Folge.

## Festkomma

Kanonische Werte sind int64. Traits sind milli-Punkte. Wahrscheinlichkeiten sind Tausendstel. Da kein Gleitkomma im Zustand liegt, entfällt der Streit, welche Sinus-Funktion auf welcher CPU gilt. Darstellung darf Gleitkomma benutzen, nachdem der Tick fertig ist, und wirft das Ergebnis weg, bevor der Hash entsteht.

## Ordnung

Sortiert wird nach Id, nicht nach Speicheradresse. Hash-Container dürfen als Index existieren. Ihre Iterationsreihenfolge ist keine Entscheidungsreihenfolge.

## Ströme

Siehe Kern. Ein System leiht sich nicht den Strom eines anderen. Der Index steigt um eins pro Zug, persistiert, und startet nicht pro Lauf bei einem unspezifizierten Wert.

## Was draußen bleibt

Mauszeiger, Fenster, FPS, Thread-Zeitplan, Locale, Zeitzone der Maschine. Die Spieluhr ist Simulationszeit und ist drin.


## C11 / WASM32 / ARM64

- Kanonische Typen haben feste Breiten: uint8_t/uint16_t/uint32_t/uint64_t und int32_t/int64_t. size_t, Pointer und native Structs sind nie serialisierte Werte.
- Keine Gleitkommawerte im Simulationszustand. Compilerflags verbieten fast-math und FMA-Reassociation; Builds setzen -fno-fast-math und -ffp-contract=off oder Toolchain-Äquivalente.
- C11 signed integer division rundet Richtung null. Mathematisches floor benötigt eine explizite floor_div-Funktion. Division durch null ist BLOCK.
- Die RNG-Abbildung auf 0..999 verwendet Rejection Sampling, nicht modulo. Der Terrain-Hash ist kein RNG-Zug: `hash_at` in `simcore/src/world_terrain.c` bildet mit `% 1001` auf 0..1000 ab; wer ihn auf Rejection Sampling umstellt, ändert jede Geländekarte und damit alle Goldwerte. Das ist eine eigene Entscheidung mit neuer Baseline, keine stille Korrektur.
- Counter-RNG: SHA-256(worldSeed || streamId || entityId || counter), mit persistiertem Counter je Stream und festgelegter Byte-Reihenfolge. Keine Ableitung aus Thread-ID oder Containeriteration.
- Der Save-Slot 24 ist kein RNG-Counter, sondern der Zeitspiegel des Ticks; der Load verlangt Gleichheit. Ein Counter-RNG je Stream bleibt davon getrennt und ist kein Zeitstand.
- std::sort ist zulässig, wenn der Comparator eine strikte totale Ordnung inklusive eindeutiger Tie-Break-ID herstellt. unordered_map/unordered_set sind nur Lookup-Strukturen; Schlüssel vor jeder Entscheidungs-, Event-, Hash- oder Persistenziteration sortieren.
- Keine rohen Struct-Bytes hashen. Jedes Feld wird einzeln mit fester Breite und Little-Endian serialisiert; Strings UTF-8 mit u32-Längenpräfix; Collections nach stabiler ID sortiert.
- COMMIT hasht nur dirty canonical sections. Root = SHA-256 über sortierte Section-ID/Section-Hash-Paare. Vollständige Reconciliation bei Snapshot (1440 Ticks), Save und Replay-Ende.

## Gate 0

Für den Desktop-Host laufen die Golden Vectors auf x86-64: RNG, Rejection Sampling, Division, Serialisierungsbytes, Section-Hashes, Root-Hash und Replay. Android ARM64 und WASM32 kommen erst mit ihren eigenen Gates hinzu; ihr Fehlen ist kein Desktop-Beleg. Abweichung ist BLOCK.


## Implementierter Host-Kernvertrag

Der aktuelle Host-Kern serialisiert Saves und Zustands-Hashes mit festen Feldbreiten und Little-Endian-Bytes. Save-Dateien tragen Magic `SCOR` und Formatversion 12; die Versionen 6–11 werden weiter gelesen. Das Rezept einer Person ist Simulationszustand und steht deshalb im Hash; die Auswahl einer Person ist Anzeigezustand und steht bewusst nicht darin. Anzeigezustand wie die Auswahl einer Person wird bewusst weder gespeichert noch gehasht: ein Klick darf den Vergleich zweier Läufe nicht verändern. Negative Ressourcenänderungen, Ressourcenunterlauf, Ressourcenüberlauf, Ticküberlauf und uninitialisierte Queries werden abgewiesen. Ein fehlgeschlagenes Laden validiert vollständig vor dem Zustandswechsel. Gebündelte Ticks und dieselbe Anzahl einzelner Ticks müssen denselben Zustand ergeben. Festkomma-Multiplikation nutzt einen portablen unsigned 128-Bit-Zwischenwert aus 32-Bit-Teilprodukten und bitweiser Division. Sie benötigt kein compiler-spezifisches `__int128` und sättigt bei Überlauf.

Der aktuelle Desktop-Host ist Raylib (D-71); er liest Views und schickt Commands. M1 hat die Parität mit echten Ausgaben belegt: Host und `simcore_cli` liefern für dieselbe 144-Tick-Sequenz Start `528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67` und Ende `19fdcd869ce048993a66972898168e8345dadd58cf6a5d41ed1f85e03e2010a6` ([M1-Beleg](../08-validation/raylib-m1-evidence.md)). M2 belegt dieselbe Parität für die Klickfolge mit 0/12/24 Ticks: `528ecc797ecb4382dbb4220cbc9e6911df717ac08bd63aca347a5b66e751cb67`, `7c21bb56f46eb9bda08573ecd137997b1333e26679bcda2b0ecb0c5af1470abe`, `007ad46e29e8322d6c5d320a87a8f4ab0919ef1a014b5263ef17d3d35a17b2f7` ([M2-Beleg](../08-validation/raylib-m2-evidence.md)). M3 belegt sie für Auswahl, Arbeitszuweisung und 288 Ticks: `de9fce0769bca8c01ccf04db59826dbe2a6d3432a56f28e8329c4d70d9ffc57c`, `107e32289a684622bdba2235fbdd047935e82041ba945feb2a168e2ef6125206`, `99138aeb26d5190103e5fb00c2ba154e6d93a78381737ddd6cf727f830707232` ([M3-Beleg](../08-validation/raylib-m3-evidence.md)). Defold, Lua und die C++-Extension sind Archiv (D-79) und nicht im Build. Android-/WASM-Builds bleiben unbestätigt, bis ihr eigenes Gate sie belegt.
