# Cross-Platform: ein Kern, ein Ergebnis

Stand 03.12.2026. Ziel: derselbe C11-Kern und dieselbe Simulation liefern auf
Linux, Web (wasm32), Android (arm64) und Windows (x64) byte-gleiche Ergebnisse
(`coreHash`, `startHash`, `drawHash`, `saveSize`, `saveSha256`, `contentDigest`).
Jede Aenderung laeuft weiter ausschliesslich als `.wpatch.json` durch
`patch-check` und `patch-apply`; es gibt kein externes CI.

## Befund am Kern

Der Kern ist fuer dieses Ziel ungewoehnlich sauber. Belegt am Baum:

- kein `float`, `double` oder `long double` in `simcore/src` und
  `cpp-core/acceptance`; nur `isqrt_u64` in `world_projectile.c`.
- kein `time`, `clock`, `rand`, `srand`, `getenv`, `setlocale`, `strtod`, `qsort`.
- kein `long` in der Simulationslogik, nur `int32_t`/`int64_t`/`uint64_t`.
- Serialisierung feldweise little-endian (`world_serialize.c`,
  `world_core.c`), Terrain und Wear sind `uint8_t`; kein Rohstruct im Save.
- Hashes laufen ueber die kanonische Serialisierung, nicht ueber Speicher;
  Padding und ABI beeinflussen `coreHash`/`saveSha256` nicht.
- SHA-256 in `determinism.c` castet die Laenge vor der Multiplikation und
  schreibt big-endian; 32- und 64-Bit-sicher.
- `world_draw.c` sortiert stabil per Insertion-Sort, kein `qsort`.

Damit ist Gleichheit nicht Wahrscheinlichkeit, sondern eine Frage des Exports
und der Build-Flags.

## Was zuerst fehlt (P1)

`cpp-core/acceptance/simcore_cli.c` gibt bei `savecheck` nur `size` und
`equal` aus. Es gibt keinen CLI-Weg zu `coreHash` und `saveSha256`; die
entstehen heute ausschliesslich ueber `scripts/parity_core.py` per `ctypes` auf
`libsimcore.so`. Auf Android und im Browser gibt es kein ctypes. Ohne einen
schmalen nativen Export (`simcore_sha256` ist in `simcore.h` bereits
vorhanden) ist kein plattformuebergreifender Beleg moeglich.

Reihenfolge:

1. `simcore_cli`: Kommandos `hash` (32 Byte hex) und `savecheck` mit `sha`.
2. `_Static_assert`-Block in `simcore/include` fuer `int32_t`/`int64_t`,
   `enum`-Groesse 4, `sizeof(simcore_command_t_payload) == 40`,
   `sizeof(simcore_config_t) == 48`; `-fshort-enums` ausschliessen.
3. `simcore/src/world_citizens.c` Multiplikation auf `int64_t` heben,
   Checksum-Vergleich in `world_load.c` auf `memcmp` der Rohbytes.
4. `cpp-core/Makefile`: MSVC-Pfad (`cl` kennt `-fPIC`, `-MMD`, `-MP`,
   `-ffp-contract` nicht) ueber eigene Variablen, nicht ueber gemeinsame
   `CFLAGS`.

## Die drei Build-Wege

Web (Emscripten, Version pinnen):

```bash
emcc -std=c11 -O2 -fno-fast-math -ffp-contract=off -I simcore/include \
  simcore/src/*.c cpp-core/acceptance/*.c -o build-wasm/simcore_cli.js \
  -sENVIRONMENT=node -sEXIT_RUNTIME=1 -sALLOW_MEMORY_GROWTH -sFILESYSTEM=0
node build-wasm/simcore_cli.js < vektor.txt
```

Browser/Worker aus denselben Objekten mit `-sENVIRONMENT=web,worker`,
`-sMODULARIZE=1`, `-sINVOKE_RUN=0`. Kein `-O3`, kein LTO, kein `-msimd128`:
integer-only heisst, SIMD bringt nichts und kostet Reproduzierbarkeit.

Android (NDK r27, Makefile mit `CC`/`AR`-Override):

```bash
make -C cpp-core CC=$TC/bin/aarch64-linux-android24-clang AR=$TC/bin/llvm-ar \
  CFLAGS="-Wall -Wextra -Werror -std=c11 -O2 -fno-fast-math -ffp-contract=off \
  -fPIE -I ../simcore/include" LDFLAGS="-pie" \
  build/simcore_cli build/test_simcore build/libsimcore.so
adb push cpp-core/build/simcore_cli /data/local/tmp/simcore_cli_arm64
adb shell /data/local/tmp/simcore_cli_arm64 < vektor.txt > android-arm64.txt
diff -u linux-x86_64.txt android-arm64.txt
```

`armeabi-v7a` bleibt aussen vor: ILP32 aendert `size_t`/`long` und damit
Format- und Groessenpfade. Wer es braucht, muss es getrennt belegen.

Windows: `clang-cl` mit denselben Semantik-Flags oder `cl /std:c11 /fp:precise`
in einem eigenen Makefile-Zweig. Der Host-Renderpfad (`host/world_projection.c`)
nutzt `float`; er ist nicht Teil der Hash-Gleichheit, Draw-Paritaet bleibt
Entscheidungsebene, keine Pixelgleichheit.

## Beleg

Ein Verifier `scripts/verify_cross.py` faehrt dieselbe Kommandoliste gegen alle
vorhandenen Artefakte und vergleicht zeilenweise die JSON-Antworten plus die
sechs Hashes. Ergebnis nach `docs/08-validation/cross-evidence.json`:

- `platform`, `revision`, `toolchain` (Name, Version, Binary-SHA, Flags)
- `coreHash`, `startHash`, `drawHash`, `saveSize`, `saveSha256`, `contentDigest`
- `abiVersion`, `referenzHash`, `tests` (executed/failed/skipped/exit)
- `gleich`: nur `true`, wenn alle sechs Werte byte-gleich zur Linux-Referenz
  sind. Fehlt eine Plattform, fehlt der Eintrag; niemand schreibt `false`.

`MIRROR_PASS` bleibt eine Aussage ueber den Linux-Lauf. Ein wasm- oder
Android-Lauf ist kein C-Build-PASS fuer Linux und umgekehrt. Fehlt `emcc`,
`ndk` oder `adb`, meldet die Stufe `TOOLCHAIN_REQUIRED`; sie meldet nie PASS.

## Patch-Reihenfolge

1. `config/patch-contracts.json`: Regel `platform` fuer `platform/**`
   (Vertraege `cross-build`, `toolchain`, `determinismus`).
2. `patch_validators`: `.cmake`, `.gradle`, `.bat`, `.cmd`, `.xml` mit
   benanntem Status (`TOOLCHAIN_REQUIRED` mit Werkzeugname), kein stilles PASS.
3. `patch_check`: deklarierte Build-Dateien ohne Parser nur dann PASS, wenn der
   native Lauf PASS ist; alles andere bleibt BLOCK.
4. `platform/web`, `platform/android`, `platform/windows` mit Build-Skripten.
5. `scripts/verify_cross.py` plus Evidence-Map-Eintrag.
6. `patch_mirror`: `cross`-Block; `MIRROR_PASS` nur bei Gleichheit aller
   vorhandenen Plattformen.
7. Doku: `patch-protocol.md`, `ci-gates.md`, `testing-strategy.md`.

Patches an `patch_check.py` oder `patch_validators.py` laufen ueber
`python3 scripts/patcher/patch_cli.py apply`, weil der alte Code sonst den
neuen prueft.

## Grenzen

In dieser VM fehlen `emcc`, das Android-NDK und `adb`. Es wurde nichts
cross-kompiliert und keine Laufzeitgleichheit gemessen. Der Plan ist aus dem
Baum und den Toolchain-Dokumentationen abgeleitet, nicht aus einem
plattformuebergreifenden Lauf. Ein Windows-Build ist hier gar nicht moeglich.
