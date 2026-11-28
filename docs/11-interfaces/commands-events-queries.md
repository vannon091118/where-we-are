# Commands, Events, Queries

Drei Arten, weil die Sprache sonst lügt.

- Ein Command kann scheitern. `DeclareWar` ohne Verband scheitert und erzeugt kein `WarDeclared`.
- Ein Event ist passiert. Es wird nicht „zurückgenommen“, sondern durch ein späteres Event korrigiert.
- Eine Query hat keinen `causedBy`-Effekt auf den Zustand. Wer in einer Query schreibt, hat die Art verwechselt.

Kausalität: `causedBy` zeigt auf die Command-Id oder Event-Id, die den Schreibvorgang ausgelöst hat. Fehlt die Ursache, ist die Nachricht ungültig, mit einer Ausnahme: der Tick selbst als Ursache `TICK` in TIME und WORLD für Verderb und Uhr.

Der Katalog ist die Menge der gültigen Namen. Ein neuer Name wird zuerst dort eingetragen.
