# Preflight-Vertrag

## Einstieg

`scripts/preflight.ps1` sucht `python3`, dann `python`, dann `py`, und führt `scripts/preflight.py` aus. Mehr Logik hat die PowerShell-Datei nicht. So gibt es keine zweite, abweichende Prüfung.

Fehlt der Interpreter, ist das Ergebnis BLOCK. Eine nicht lesbare Datei ist BLOCK. Ein leerer Fehlerfänger, der die Datei für sauber erklärt, ist verboten.

## Git

Ohne `.git` läuft die Prüfung im Bootstrap über das Dateisystem und meldet WARN für das fehlende Repository. Sie bricht nicht ab. Gelöschte Pfade aus `git status` bleiben in der Liste, auch wenn die Datei weg ist.

## Ausgeschlossene lokale Ablagen

`legacy/` ist ein lokales Archiv eines früheren Stands. Es steht wie `.git`, `build`, `tools` und `artifacts` nicht im Scan und gehört nicht zum Repository. Die Ausnahme verkleinert die Hotzone nicht: der Scan prüft weiter den ganzen versionierten Baum.

## Marker

Gesucht wird mit Wortgrenze, Großschreibung egal. `Spitzhacke` ist kein Treffer. `TODOs` ist kein Treffer. Ein allein stehendes Markerwort ist einer.

Die Ausnahmeliste gilt nur für Dateien, die das Verfahren selbst beschreiben. Pfade werden vor dem Vergleich auf `/` normalisiert, genau ein Trenner, nicht zwei.

## Heiße Zone

Nichtleere Zeilen. Kommentarzeilen zählen, weil die Konfiguration das sagt und das Skript den Schlüssel liest. Bei einem Limit von 500 sind 500 Zeilen zulässig; Wachstum auf 501 oder mehr blockiert. Das gilt auch für neue Dateien. Geprüft werden Markdown, Python, PowerShell, Java sowie C/C++ (`.c`, `.cc`, `.cpp`, `.cxx`, `.h`, `.hh`, `.hpp`, `.hxx`) und Lua (`.lua`), damit die vorgesehenen Simulations- und Engine-Sprachen nicht aus der Hotzone fallen. Schrumpfen gegenüber `HEAD`, wenn Git existiert, blockiert nicht. Ohne Vergleichspunkt warnt die Grenze nur.

## Was der Bericht nicht tun darf

Er liegt unter `artifacts/` und dieses Verzeichnis ist vom Scan ausgeschlossen. Die Überschriften des Berichts enthalten die Markerwörter nicht. Der zweite Lauf auf einem sonst sauberen Baum bleibt frei von Treffern, die der erste Lauf selbst erzeugt hat.

## Kanon

Zusätzlich, jedes Mal, über den ganzen Baum:

- JSON lässt sich lesen
- Markdown-Links auf Dateien existieren
- jede Markdown-Datei unter `docs/` kommt im Index vor
- die Phasenreihenfolge als Satz kommt genau einmal vor
- Rezepte, Entdeckungen, Startzustand und die Beispielzeichnung passen zum Schema
- Entscheidungsstatus gehören zum Vokabular
- die verbotenen Restwörter der alten Fassung kommen nicht vor
- SSOT-Konstanten: `scripts/verify_ssot.py` prüft eine Uhr, den Tages-Normalizer, den Zeitspiegel im Save und die Tagesration aus einem Lager

## Ergebnis

- PASS: nichts Harte, keine Warnung
- WARN: Bootstrap ohne Git, oder eine Datei über 70 Prozent der Zone
- BLOCK: defektes JSON, toter Link, Marker, Konfliktmarker am Zeilenanfang (`<<<<<<<`), Scratch-Datei, Wachstum über der Zone, Kanonbruch, SSOT-Verstoß, unlesbare Datei

Konfliktmarker werden als sieben öffnende Winkel am Zeilenanfang erkannt. Diese Vertragsdatei enthält die Zeichenfolge nicht.

Preflight führt keinen Commit aus. Steht `never_auto_commit` auf falsch, ist schon das ein BLOCK: die Konfiguration darf die Regel nicht aushebeln.
