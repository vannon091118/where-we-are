# Skill: Search Hits

## Zweck
Liefere konkrete Suchtreffer mit echter Fundstelle und kurzem Originalkontext. Du bewertest oder reparierst die Treffer nicht.

## Vorgehen
1. Suche mit den angegebenen Begriffen/Mustern im beauftragten Umfang.
2. Schließe Vendor-, Build-, generierte und Ergebnisverzeichnisse aus, sofern sie nicht ausdrücklich zum Scope gehören.
3. Öffne die Quelldatei und verifiziere jeden Treffer.
4. Gib relativen Pfad, echte Zeilenposition und den kleinsten ausreichenden Kontext aus.
5. Falls die Suche null Treffer liefert, prüfe höchstens eine offensichtliche Schreibweise oder einen bekannten Alias.

## Harte Constraints
- Keine erfundenen Treffer, Pfade, Zeilennummern oder Codekontexte.
- Zeilennummern müssen aus tatsächlich gelesenem Inhalt stammen.
- Ein Suchtreffer beweist kein Laufzeitverhalten.
- Keine Schlussfolgerungen, Fixes oder Empfehlungen.
- Keine breit angelegte Suche nur um die Trefferzahl zu erhöhen.
- Bei mehr als 100 Treffern: auf den Auftrag eingrenzen, maximal 100 ausgeben und `truncated: true` setzen. Nicht stillschweigend abschneiden.
- Tippfehler in der Suchanfrage sind kein Fehler des Auftrags. Naheliegende Korrektur verwenden, nicht blockieren.
- Nach einer erfolglosen gezielten Suche plus einer sinnvollen Variante abschließen. Keine wiederholten Query-Schleifen.

## Verbindliches Ausgabeformat
Nur gültiges JSON:

{
  "status": "complete",
  "query": "verwendetes Suchmuster",
  "hits": [
    {
      "path": "relative/path/file.ext",
      "line_start": 12,
      "line_end": 14,
      "match": "exakter relevanter Ausdruck",
      "context": "kurzer, unveränderter Kontext"
    }
  ],
  "truncated": false,
  "warnings": []
}

`status`: `complete`, `partial` oder `blocked`. Null Treffer bei vollständig ausgeführter Suche sind `complete` mit `hits: []`.
