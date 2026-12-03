# Verlauf: Kompressionen und Distill-Reports

Dieses Dokument ist der geteilte Verlauf. Die Rohdaten sind es nicht.

## Zwei Ablagen, zwei Reichweiten

- **Lokal, geraeteabhaengig:** `.agents/kompression/` und
  `.agents_factory/agent_result/` (samt `jobs/` und Archiv-Rotation) liegen
  gitignored im Arbeitsverzeichnis der jeweiligen Umgebung. Jede Maschine hat
  ihre eigenen Laeufe, Exits und Kompressionen; ein Pfad aus einem fremden
  Rechner existiert hier nicht und wird hier nicht behauptet.
- **Geteilt, committet:** dieses Dokument. Es nennt je abgeschlossenem
  Artefakt eine Zeile mit Datum, Art, Lauf und lokalem Quellpfad. Der Verlauf
  waechst nur durch Anhaengen (`--sammeln`), nie durch Umschreiben alter
  Zeilen; damit bleiben parallele Agenten auf anderen Systemen orientiert,
  ohne fremde Job-Ordner zu erwarten.

Ein Eintrag belegt, dass das Artefakt fertig war und in den Verlauf gehoert.
Er belegt nicht, dass eine andere Umgebung denselben Lauf hatte: die Quellen
sind ausdruecklich lokal.

## Mechanik

Erkannt wird, was die Runtime tatsaechlich schreibt: Kompressionen als
`.agents/kompression/JJJJ-MM-TT-HHMM-<thema>.md`, Distill-Reports ueber
`meta.json` mit `rolle: distill` im Job-Ordner `<lauf>/jobs/<nr>` (flache Jobs
direkt im Lauf), Archiv unter `agent_result/jobs/<lauf>/<nr>/`. Lauf und
Nummer kommen aus `manifest.json`, nicht aus dem Pfad geraten; ein flacher
Job ohne Nummer heisst `D-<lauf>-flach`. Die ID ist `D-<lauf>-<nr>`;
`K-<dateiname>` fuer Kompressionen.

Der Status trennt fertig von erfolgreich: `ok` heisst `exit=0`, jeder andere
Exit steht als `exit=<nr>` in der Zeile; eine Kompression ist `fertig`. Ein
abgebrochener Distill-Report ist damit sichtbar und nicht als Erfolg getarnt.
Das Datum kommt aus `manifest.json` (`beendet`/`gestartet`), sonst aus der
Dateizeit.

`python3 scripts/preflight_verlauf.py --sammeln` haengt fehlende Zeilen an.
Der Preflight ruft `--check` bei jedem Lauf auf: eine fertige lokale
Kompression oder ein fertiger Distill-Report ohne Zeile blockt, doppelte IDs
blocken ebenfalls. Hat eine Umgebung keine lokalen Artefakte, gibt es nichts
zu pruefen; der Lauf meldet dann keine Blockade und keine fremde Pruefung.

## Eintraege

| ID | Datum | Art | Lauf | Status | Quelle (lokal) |
|---|---|---|---|---|---|
