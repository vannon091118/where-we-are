# Beleg: Werkbank im echten TTY

**Stand:** 425d2d0 (Inhaltsstand der Werkbank; Commits danach ändern nur diese
Seite, das Skript und `audit/`)

Die Werkbank ist eine Vollbildkonsole (`tools/werkbank-live.mjs`): sie schaltet
den alternativen Bildschirm ein, liest Tasten im Raw-Modus und zeichnet bei
jeder Eingabe neu. Bis hierher war nur der `--once`-Pfad gegen die
Golden-Ausgabe geprüft; der interaktive Pfad war ungefahren. Diese Seite belegt
ihn.

## Aufruf

```bash
python3 scripts/verify_werkbank_tty.py
```

Das Skript öffnet eine echte Pseudoterminal (`pty.openpty`), startet dort
`node tools/werkbank-live.mjs` — ohne `--once`, ohne `--zustand`, also mit dem
echten Laufzeitstand — und schickt die Tasten der Reihe nach. Nach jeder Taste
wartet es über `select` auf den erwarteten Screen, nicht auf eine Zeit. `q`
muss den Prozess mit Exit 0 beenden. Fehlt ein Screen, endet der Lauf mit
`BLOCK` und Exit 1; das Gate (`bash scripts/ci_lokal.sh`, Schritt
„Werkbank-TTY“) ruft dasselbe Skript auf.

## Mit einem bestimmten Lauf: `--run <nr>`

```bash
python3 scripts/verify_werkbank_tty.py --run 78
```

Mit `--run` startet der Verifier die Konsole als `node tools/werkbank-live.mjs
--run <nr>` und verlangt danach strengere Bilder: das Startbild muss `RUN `
zeigen, Taste 1 muss `JOBS (` rendern. Kennt die Werkbank den Lauf nicht, gilt
das als `BLOCK` und der Lauf endet mit Exit 1 — sie fällt dann auf `KEIN LAUF`
zurück, und ein stiller Durchlauf wäre genau der Fehler, den dieser Verifier
finden soll. Ohne `--run` bleibt das Verhalten unverändert: dann ist der
Leerlauf-Screen `KEIN LAUF` samt `Kein offener Lauf.` das erwartete Bild.

Beide Fälle am 04.12.2026 gefahren:

```
python3 scripts/verify_werkbank_tty.py            => Exit 0, WERKBANK_TTY: PASS
python3 scripts/verify_werkbank_tty.py --run 999  => Exit 1
  BLOCK: --run 999: die Werkbank kennt keinen Lauf 999
  BLOCK: --run 999: Taste 1 rendert keine Jobliste
```

Der Fall `JOBS (` mit einem echten archivierten Lauf ist auf dieser Maschine
**nicht** gefahren: `.agents_factory/agent_result/jobs/` existiert hier nicht
(der Ordner entsteht erst, wenn die Rotation einen Lauf dorthin verschiebt),
und einen Lauf zu erfinden wäre eine Attrappe. Die Assertion steht im Skript und greift, sobald
ein Lauf im Archiv liegt.

## Lauf vom 04.12.2026

```
=== Screen nach Start ===
 WERKBANK  4.12.2026, 17:54:32
KEIN LAUF
LAST_RUN=78   Status.0=da Status.1=fehlt COMMIT.OK=leer FREI   DAEMON=aus
INBOX=0   WORKER=?   LEASES=0   REVIEWS queue=0 blocker=0
-----------------------------------------------------------
Kein offener Lauf. Start: node .agents_factory/ci/pipeline.mjs --zyklus "<Aufgabe>"
=== Screen nach Taste 2 ===
WARTESCHLANGE  0 Review(s), 0 offene Blocker
  datei                                                   request      versuche
  (leer)

OFFENE BLOCKER
  (keine)
=== Screen nach Taste 3 ===
EREIGNISSE  Sperren und Hook-Reviews
  (keine)
-----------------------------------------------------------
q beenden   r neu zeichnen   1 Jobs   2 Warteschlange   3 Ereignisse
=== Screen nach Taste 1 ===
 WERKBANK  4.12.2026, 17:54:32
KEIN LAUF
LAST_RUN=78   Status.0=da Status.1=fehlt COMMIT.OK=leer FREI   DAEMON=aus
INBOX=0   WORKER=?   LEASES=0   REVIEWS queue=0 blocker=0
-----------------------------------------------------------
Kein offener Lauf. Start: node .agents_factory/ci/pipeline.mjs --zyklus "<Aufgabe>"
TTY: Exit nach q = 0
WERKBANK_TTY: PASS (1, 2, 3 gerendert, q beendet mit 0)
```

Was das belegt und was nicht:

- Belegt ist der interaktive Pfad selbst: Raw-Modus, Redraw je Taste, die
  Panelwechsel 2 (Warteschlange) und 3 (Ereignisse), die Rückkehr auf 1 und das
  Beenden mit `q` (Exit 0).
- Panel 1 zeigt hier `KEIN LAUF`, weil in diesem Arbeitsbaum kein Lauf im
  Archiv liegt (der Ordner `agent_result/jobs/` existiert auf dieser Maschine
  nicht; Run-Ordner sind lokal und nicht versioniert). Die Jobliste selbst ist über den `--once`-Goldenpfad in
  `tools/werkbank-test.mjs` abgedeckt, nicht durch diese Seite.
- Die Tastatur wird über eine PTY eingespeist, nicht über eine Attrappe: der
  Prozess sieht ein Terminal (`process.stdout.isTTY` wahr), sonst würde er
  seinen Einmalpfad nehmen und die Tasten gar nicht lesen.
