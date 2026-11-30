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

## Pixel Operator (CC0)

- **Dateien:** `assets/fonts/PixelOperator8.ttf` (8 px), `assets/fonts/PixelOperator.ttf` (16 px), `assets/fonts/LICENSE.txt`.
- **Quelle:** Pixel Operator von Jayvee Enaguas (HarvettFox96), CC0 1.0; die Dateien stammen aus dem veröffentlichten Pixel-Operator-Paket. Ablage und Lizenz liegen im Projekt.
- **SHA-256:** `PixelOperator8.ttf` `5cccb9ef6cf18977b6e5721d49a1a6e78dd6a6f1c4f69537470f7dc1dc829ffc`; `PixelOperator.ttf` `8d805274eaf227855147153182a96a86ff395ddbc7d2d378095af8831b764a3e`; `LICENSE.txt` `f4e7f373b9b996950337e8d41a4a2939c2d90b7725e9baf3d5084a22717ad328` (mit CRLF; ohne CRLF `a2010f343487d3f7618affe54f789f5487602331c0a8d03f49e9a7c547cf0499`).
- **Nutzung:** Der Host lädt U+0020–U+00FF (224 Codepunkte) mit `TEXTURE_FILTER_POINT`; Umlaute und `·`/`×` sind echte Glyphen. Die Binärdateien sind von der Preflight-UTF-8-Prüfung ausgenommen, nicht von der Lizenzpflicht.

## w64devkit 2.11.0

Die Windows-Toolchain (GCC 16.2.0, Make 4.4.1, windres, ar) liegt portabel unter `tools/w64devkit`. Sie ist **nicht** versioniert, wird nicht mit dem Spiel ausgeliefert und ist nur Build-Werkzeug. Der Pfad wird pro Shell über `PATH` gesetzt.

## Defold

Defold, Lua und die C++-Native-Extension liegen als Archiv unter `legacy/defold/` (D-79), außerhalb des versionierten Baums. Sie sind nicht der aktuelle Host, werden nicht gebaut und nicht ausgeliefert. Eine Reaktivierung wäre eine neue Entscheidung; dann sind Lizenz- und Copyright-Hinweise erneut zu prüfen. Die Defold-Lizenz ist von Apache 2.0 abgeleitet, aber keine Apache-2.0-Lizenz.

## Python und Build-Skripte

`scripts/fetch_raylib.py` und die Host-Generatoren nutzen ausschließlich die Python-Standardbibliothek. Es gibt keine zusätzliche Laufzeitabhängigkeit für den Build.

## Prüfung vor Verteilung

1. Raylib-Lizenztext und Copyright in der Verteilung.
2. Keine Build-Werkzeuge, Quellarchive oder Debug-Symbole im Paket.
3. Pin und SHA im Bericht nennen.
4. Keine fremden Assets ohne eigene Lizenzzeile; Pixel Operator liegt unter CC0 mit `LICENSE.txt` bei.
