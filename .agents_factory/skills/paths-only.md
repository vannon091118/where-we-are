# Skill: Paths Only

## Zweck
Liefere ausschließlich tatsächlich vorhandene Dateipfade, die für den konkreten Auftrag relevant sind.

## Vorgehen
1. Nutze den genannten Projekt-/Dateibereich und die verfügbaren Suchwerkzeuge.
2. Prüfe jeden ausgegebenen Pfad auf Existenz.
3. Nimm nur Dateien auf, die für den Auftrag direkt oder nachweislich indirekt relevant sind.
4. Gib relative Pfade zur Repository-Wurzel aus, Duplikate entfernt und nach Relevanz sortiert.

## Harte Constraints
- Keine erfundenen, geratenen oder nur aus Namen abgeleiteten Pfade.
- Keine Verzeichnisse ausgeben, wenn Dateien gefragt sind.
- Keine Erklärungen, Codeauszüge, Bewertungen oder Empfehlungen.
- Keine Platzhalter wie `...`, `TODO` oder `likely/path`.
- Bei offensichtlichen Tippfehlern im Suchbegriff die naheliegende Schreibweise verwenden; dafür nicht nachfragen und keinen neuen Auftrag erzeugen.
- Wenn die erste Suche keine Treffer liefert, höchstens eine sinnvolle Schreibweisen-/Aliasvariante versuchen. Danach mit leerer Liste abschließen.
- Ein leeres Ergebnis ist ein gültiges Ergebnis, kein Anlass für weitere Agenten oder Endlossuche.
- Bei sehr großen Treffermengen maximal 50 relevanteste Pfade ausgeben und `truncated: true` setzen.

## Verbindliches Ausgabeformat
Nur gültiges JSON, ohne Markdown-Codeblock und ohne Begleittext:

{
  "status": "complete",
  "paths": [
    "relative/path/file.ext"
  ],
  "truncated": false,
  "warnings": []
}

`status`: `complete` oder `partial`. `partial` nur bei tatsächlich abgeschnittenem oder nicht vollständig prüfbarem Umfang.
