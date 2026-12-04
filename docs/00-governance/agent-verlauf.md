# Verlauf: Kompressionen und Distill-Reports

Dieses Dokument ist der geteilte Verlauf. Die Rohdaten sind es nicht.

## Zwei Ablagen, zwei Reichweiten

- **Lokal, geraeteabhaengig:** `.agents/kompression/` und
  `.agents_factory/agent_result/` (samt `jobs/` und Archiv-Rotation) liegen
  gitignored im Arbeitsverzeichnis der jeweiligen Umgebung. Jede Maschine hat
  ihre eigenen Laeufe, Exits und Kompressionen; ein Pfad aus einem fremden
  Rechner existiert hier nicht und wird hier nicht behauptet.
- **Geteilt, committet:** dieses Dokument und je Artefakt eine Datei unter
  `verlauf/<ID>.md`. Sie enthaelt Kopf (Datum, Art, Lauf, Status, lokale
  Quelle), den vollstaendigen Inhalt und seinen `sha256`. Die Tabelle hier
  verlinkt das Dokument. Damit liegt der Report selbst im Repo, nicht nur ein
  Zeiger auf einen Pfad, den es auf einem anderen Rechner nicht gibt.

Der Verlauf waechst durch Anhaengen (`--sammeln`): neue Datei, neue Zeile.
Alte Dokumente bleiben stehen; ihr Digest bindet sie an den Inhalt, aus dem
sie entstanden sind.

## Mechanik

Erkannt wird, was die Runtime tatsaechlich schreibt: Kompressionen als
`.agents/kompression/JJJJ-MM-TT-HHMM-<thema>.md`, Distill-Reports ueber
`meta.json` mit `rolle: distill` im Job-Ordner `<lauf>/jobs/<nr>` (flache Jobs
direkt im Lauf), Archiv unter `agent_result/jobs/<lauf>/jobs/<nr>/`. Lauf und
Nummer kommen aus `manifest.json`, nicht aus dem Pfad geraten; ein flacher
Job ohne Nummer heisst `D-<lauf>-flach`. Die ID ist `D-<lauf>-<nr>`;
`K-<dateiname>` fuer Kompressionen.

Der Status trennt fertig von erfolgreich: `ok` heisst `exit=0`, jeder andere
Exit steht als `exit=<nr>` in der Zeile; eine Kompression ist `fertig`. Ein
Job, den das Manifest als `fehler` fuehrt, wird nicht gesammelt und blockt mit
seinem Pfad, auch wenn ein altes `exit: 0` im `meta.json` steht. Ein
abgebrochener Distill-Report ist damit sichtbar und nicht als Erfolg getarnt.
Das Datum kommt aus `manifest.json` (`beendet`/`gestartet`), sonst aus der
Dateizeit.

Ein Job ohne `result.md` (Abbruch vor dem Schreiben) erscheint nicht im
Verlauf: ohne Ergebnis gibt es keinen Inhalt, nur einen Zustand. Die Runtime
fuehrt ihn im Manifest; der geteilte Verlauf traegt ausschliesslich fertige
Artefakte.

Laufende Jobs (`manifest.status: running`) sind nicht fertig und kommen nicht
in den Verlauf; liegt trotzdem ein `result.md` daneben, blockt der Lauf mit
"laeuft noch (running)" statt still zu verschwinden. Ein Report ohne `exit`
blockt mit "nicht abgeschlossen", eine unlesbare Datei oder ein unlesbares
Manifest blockt mit ihrem Pfad statt mit einem Absturz oder einem
Rueckfall auf ein veraltetes `exit`.

`python3 scripts/preflight_verlauf.py --sammeln` schreibt fehlende Dokumente
und Zeilen. Der Preflight ruft `--check` bei jedem Lauf auf: eine fertige
lokale Datei ohne Zeile oder Dokument blockt, ein Dokument mit abweichendem
Titel, Kopf (Datum, Art, Lauf, Status, Quelle), falschem Inhalt oder falschem
Digest blockt; `--sammeln` repariert ein solches Dokument. Eine Zeile ohne
Artefakt und ohne Dokument meldet `--sammeln` und entfernt sie, statt sie
stillschweigend zu ignorieren. Doppelte IDs und kaputte
Zeilen blocken ebenfalls. Hat eine Umgebung keine lokalen Artefakte, gibt es
nichts zu pruefen; der Lauf meldet dann keine Blockade und keine fremde
Pruefung.

Aufraeumen ist opt-in: `--prune` loescht lokale Kompressionen nur dann, wenn
Dokument und Tabellenzeile in `HEAD` committet **und** im Upstream
(Remote-Tracking-Ref) veroeffentlicht sind und der Digest passt. Veraltete
Dokumente, fehlende Zeilen, nur gestagte Aenderungen oder ein lokaler Commit
ohne Push lassen die Datei stehen ("nicht in HEAD committet" bzw. "nicht im
Upstream veroeffentlicht"). Fehlt die Upstream-Konfiguration, wird
`origin/<branch>` verwendet. Lauf-Ordner bleiben lokal, weil die Runtime sie
archiviert und rotiert (`AGENT_RESULT_KEEP`).

Eigentuemer des Formats ist `scripts/verlauf_format.py` (Tabelle, Kopf,
Dokument, Pruefung); `preflight_verlauf.py` und `verlauf_prune.py` bauen keine
Zeilen oder Koepfe selbst.

## Eintraege

| ID | Datum | Art | Lauf | Status | Dokument |
|---|---|---|---|---|---|
