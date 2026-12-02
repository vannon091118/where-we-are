# Arbeitsablauf

0. Laeuft eine Pipeline, wird nicht gewartet: Doku-Kontrolle, Repo-Pfad-Check, Ordner-Hierarchie und Hygiene statisch gegen den Baum pruefen und korrigieren, die README ohne Technik auf den Projektstand ziehen. Ohne Bedarf genau ein kleiner, abgegrenzter Scope. Die eigentliche Arbeit ist der Distill-Report des Laufs. Die Runtime arbeitet ereignisgesteuert: kein Polling, kein `sleep`, keine wiederholten Echos, keine Timeout-Steuerung. Slot B belegt eine freie Kapazitaet mit Nebenarbeit (Review zuerst, sonst Hygiene); der Bericht steht im Run unter `nebenbahn/`.

1. Vertrag und Owner lesen. Einen, nicht vierzig.
2. Preflight. Blockade zuerst beseitigen.
3. Änderung am Owner-Dokument und an `content/`, wenn sich eine Zahl ändert.
4. Inventar, Katalog und String-Matrix nur mitziehen, wenn sich Schnittstelle oder Text wirklich ändern.
5. Preflight erneut.
6. Diff, Zeilen, Belege nennen. Auf Freigabe warten. Den Distill-Report quittieren, bevor Git schreibt: Checkliste abhaken, `--resume`; `Last run` setzt der Finalizer erst danach.

Keine parallelen Umbauten an demselben Zustand. Die Phasenreihenfolge hat eine Datei. Wer eine zweite anlegt, hat die Arbeit nicht verstanden.

## Review-Kette (Stand 2026-12-02)

Jede Dateiaenderung erzeugt ueber den After-Hook einen Queue-Eintrag. Ohne
aktiven Pipeline-Lauf startet der Hook `pipeline.mjs --review` sofort; mit Lauf
uebernimmt Slot B die Queue vor Hygiene und Fallback. Der Reviewer liefert den
Vertrag `factory.review/v1` (Schema, Request, Datei, Content-, Diff- und
Kriterien-Hash, Urteil, Findings, Reviewer-Identitaet); Texttreffer nach
GO/NO_GO gibt es nicht. Ein GO gilt nur fuer den gespeicherten Hash einer Datei.
NO_GO erzeugt Blocker und Fix-Aufgabe; freigegeben wird nur mit neuem GO auf
dem korrigierten Stand und abgehakter Aufgabe. Checkpoints, Blocker und Fixes
liegen unter `.agents_factory/state/reviews`, der aktive Request in
`.agents_factory/state/request.json`. Ein Job ohne Lease ist
`WAITING_FOR_EVENT`; bei aktiven Jobs wird nach deren Exit erneut geprueft.
Bleibt kein Job aktiv und keine Lease frei, endet er mit exit 97, nicht durch
Polling oder Timeout. Slot B reserviert vor den Hauptjobs; `naechsteNebenarbeit()`
entscheidet Review vor Hygiene vor Fallback. Berichte und stdout/stderr liegen
unter `nebenbahn/` im Run-Ordner.
