# Determinismusvertrag für C++, WASM32 und ARM64

Der Zustand ist ausschließlich eine Funktion aus Weltseed, Content-Hash, Regelversion und geordnetem Command-Log. Kamera, Beobachtung, Render-FPS, Wandzeit, Thread-Scheduling und Locale dürfen keinen kanonischen Zustand verändern.

## Zahlen und Compiler

- Kanonische Typen haben feste Breiten: uint8_t/uint16_t/uint32_t/uint64_t und int32_t/int64_t. size_t, Pointer und native Structs sind nie serialisierte Werte.
- Keine Gleitkommawerte im Simulationszustand. Compilerflags verbieten fast-math und FMA-Reassociation; Builds setzen -fno-fast-math und -ffp-contract=off oder Toolchain-Äquivalente.
- C++ signed integer division rundet Richtung null. Mathematisches floor benötigt eine explizite floor_div-Funktion. Division durch null ist BLOCK.
- Abbildung auf 0..999 verwendet Rejection Sampling, nicht modulo.

## RNG

Counter-RNG: SHA-256(worldSeed || streamId || entityId || counter). Eingaben haben explizite Byte-Reihenfolge. Die ersten acht Digest-Bytes werden als u64 in festgelegter big-endian-Lesereihenfolge interpretiert. Jeder Stream hat einen persistenten Counter. Kein globaler Generator und keine Ableitung aus Thread-ID oder Containeriteration.

## Ordnung

- Jede Entscheidung sortiert nach vollständigem totalem Schlüssel mit eindeutiger Tie-Break-ID. std::sort ist zulässig, wenn der Comparator eine strikte totale Ordnung herstellt.
- unordered_map/unordered_set sind Lookup-Strukturen, niemals Entscheidungs-, Event-, Hash- oder Persistenzreihenfolge. Schlüssel vor Nutzung sortieren.
- Worker erzeugen private Command-Puffer; Owner mischt sie nach tick, phase, priorityClass, sequence, commandId.

## Serialisierung und Hash

Keine rohen Struct-Bytes: Padding, Alignment und ABI sind plattformabhängig. Jedes Feld wird einzeln mit fester Breite und Little-Endian serialisiert. Strings sind UTF-8 mit u32-Längenpräfix; Collections nach stabiler ID sortiert; optionale Werte haben ein Präsenzbyte.

Owner halten Hashes kanonischer Zustandsabschnitte. COMMIT hasht nur dirty Sections. Root = SHA-256 über sortierte Section-ID/Section-Hash-Paare. Vollständige Reconciliation bei Snapshot (1440 Ticks), Save und Replay-Ende. Identitätsrecords bleiben Teil des Zustands, werden aber nicht pro Tick vollständig neu gescannt.

## Gate 0

Golden Vectors müssen auf x86-64, Android ARM64 und WASM32 identisch sein: RNG, Rejection Sampling, Division, Serialisierungsbytes, Section-Hashes, Root-Hash und Replay mit mindestens 100.000 Commands. Abweichung ist BLOCK.
