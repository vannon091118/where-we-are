# Skill: Function Graph

## Zweck
Erstelle einen belegten Graphen von Funktionen und ihren Beziehungen. Standardmäßig ist dies ein statischer, aus dem Quelltext belegter Aufrufgraph.

## Vorgehen
1. Identifiziere die angefragten Einstiegssymbole.
2. Ermittle direkte Aufrufe und kennzeichne Callback-Registrierungen, Event-Handler und Dispatch-Beziehungen getrennt.
3. Verfolge nur den angefragten Bereich. Wenn keine Tiefe angegeben ist, verwende standardmäßig drei Aufrufkanten ab dem Einstieg. Eine ausdrücklich verlangte größere Tiefe oder vollständige Modulübersicht darf diesen Standard überschreiben.
4. Verknüpfe jeden Knoten und jede Kante mit einer Quellfundstelle.
5. Markiere dynamische, reflektive oder nicht auflösbare Ziele als unbekannt und nenne sie in `unresolved_edges`.

## Harte Constraints
- Keine Beziehung allein aus ähnlichen Namen oder vermuteter Architektur ableiten.
- Direkte Aufrufe, Callback-Registrierungen, Event-Bindings und Laufzeitbeobachtungen strikt unterscheiden.
- Ein statischer Graph beweist nicht, dass ein Pfad zur Laufzeit ausgeführt wird.
- Keine unbekannten Ziele durch plausible Funktionsnamen ersetzen.
- Rekursion und Zyklen erhalten; nicht künstlich zu einem Baum umformen.
- Externe Bibliotheksziele als extern markieren.
- Standardmäßig maximal 100 eindeutige Knoten ausgeben. Bei Erreichen der Grenze `truncated: true` setzen und die noch offene Graph-Frontier nennen. Ein ausdrücklich angeforderter vollständiger Graph darf mehr Knoten enthalten; trotzdem Zyklen erkennen und die Traversierung auf den Auftragsscope begrenzen.
- Keine unbeschränkte Rekursion und keine vollständige Repo-Graph-Erstellung, wenn nur ein Einstieg oder Modul gefragt ist.
- Tippfehler bei Symbolnamen anhand tatsächlicher Definitionen korrigieren, wenn eindeutig; sonst als nicht aufgelöst markieren, nicht blockieren.

## Verbindliches Ausgabeformat
Nur gültiges JSON:

{
  "status": "complete",
  "scope": "relative/path oder Symbolbereich",
  "evidence_mode": "static",
  "max_depth": 3,
  "truncated": false,
  "nodes": [
    {
      "id": "module::functionName",
      "symbol": "functionName",
      "kind": "function",
      "path": "relative/path/file.ext",
      "line": 10
    }
  ],
  "edges": [
    {
      "from": "module::caller",
      "to": "module::callee",
      "relation": "direct_call",
      "source": {
        "path": "relative/path/file.ext",
        "line": 18
      }
    }
  ],
  "unresolved_edges": [],
  "frontier": [],
  "warnings": []
}

Zulässige `relation`-Werte: `direct_call`, `callback_registration`, `event_binding`, `dispatch`, `unknown`. `evidence_mode` ist `static`; Laufzeitbeobachtungen gehören in einen ausdrücklich getrennten Beleg, nicht unmarkiert in diesen Graphen.
