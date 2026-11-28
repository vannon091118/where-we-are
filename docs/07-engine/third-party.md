# Drittanbieter und Lizenzen

## Raylib 5.5

- **Pin:** Tag `5.5`, Commit `c1ab645ca298a2801097931d1079b10ff7eb9df8`.
- **Quelle:** `https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz`
- **SHA-256:** `aea98ecf5bc5c5e0b789a76de0083a21a70457050ea4cc2aec7566935f5e258e`
- **Abruf:** `scripts/fetch_raylib.py` prüft den SHA vor dem Entpacken; ein abweichender Tarball ist ein Buildfehler.
- **Build:** statisch mit `PLATFORM=PLATFORM_DESKTOP`, `RAYLIB_LIBTYPE=STATIC`, `GRAPHICS=GRAPHICS_API_OPENGL_21`.
- **Lizenz:** zlib. Die Erlaubnis erlaubt Nutzung, Änderung und Weitergabe, verlangt aber den Copyright-Hinweis und den Lizenztext in der Verteilung. Der vollständige Text steht in der Raylib-Quelle unter `LICENSE`; vor einer Veröffentlichung wird er in die Credits oder eine mitgelieferte Lizenzdatei aufgenommen.
- **Keine Laufzeit-DLL:** Der Host linkt `libraylib.a`; es gibt keine Raylib-DLL neben der EXE.
- **Sicherheit:** Der Pin wird bei jedem Engine-Slice geprüft. Eine Aktualisierung ist ein eigener Beleg, kein stiller Nebeneffekt.

## w64devkit 2.11.0

Die Windows-Toolchain (GCC 16.2.0, Make 4.4.1, windres, ar) liegt portabel unter `tools/w64devkit`. Sie ist **nicht** versioniert, wird nicht mit dem Spiel ausgeliefert und ist nur Build-Werkzeug. Der Pfad wird pro Shell über `PATH` gesetzt.

## Defold

Defold, Lua und die C++-Native-Extension bleiben als Zwischenstand im Repository. Sie sind nicht der aktuelle Host und werden nicht ausgeliefert. Falls sie später wieder aufgenommen werden, sind ihre Lizenz- und Copyright-Hinweise erneut zu prüfen; die Defold-Lizenz ist von Apache 2.0 abgeleitet, aber keine Apache-2.0-Lizenz.

## Python und Build-Skripte

`scripts/fetch_raylib.py` und die Host-Generatoren nutzen ausschließlich die Python-Standardbibliothek. Es gibt keine zusätzliche Laufzeitabhängigkeit für den Build.

## Prüfung vor Verteilung

1. Raylib-Lizenztext und Copyright in der Verteilung.
2. Keine Build-Werkzeuge, Quellarchive oder Debug-Symbole im Paket.
3. Pin und SHA im Bericht nennen.
4. Keine fremden Assets ohne eigene Lizenzzeile.
