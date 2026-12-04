# Phasen-Audit

## Zweck

Am Ende jeder Phase prueft ein eigener Sub-Agent den Stand, bevor ein PR oder
Merge freigegeben wird. Der Audit ist kein Bauchgefuehl: zehn feste Kategorien,
Punktwert je Kategorie, Schwelle, Auftraege. Der Agent liest und fuehrt hoechstens
lesende Befehle aus; er aendert nichts.

## Kategorien

Jede Kategorie wird mit `0.00` bis `10.00` bewertet, mit einem Satz Begruendung
und einem Beleg (Datei:Zeile oder Befehl mit Ergebnis).

| Prueffeld | Was zaehlt |
|---|---|
| Auftragserfuellung | Scope der Phase eingehalten, kein Spielcode, keine erfundene Doku |
| Korrektheit | Module tun, was sie behaupten; Grenzfaelle tragen |
| Pfadsicherheit | absolute Pfade, `..`, Symlinks, Doppelziele, unbekannte Felder, keine Shell-Ausfuehrung |
| Transaktion | Staging, Journal, Rollback bei jeder Abbruchart, Hash-Verifikation |
| Native Wahrheit | echter C11-Build, Referenz nur aus nativen Laeufen, `MIRROR_PASS` ist kein C-PASS |
| Determinismus | zwei Laeufe gleicher Hash, Quellenbindung, feste Belege |
| Testqualitaet | positive und negative Gegenprobe, Red-Team-Eintrag, tatsaechlich ausgefuehrt |
| Dokumentationswahrheit | nur implementiertes Verhalten, Links, INDEX, keine veralteten Befehle |
| Wartbarkeit | Modulgroessen in der Hotzone, klare Zustaendigkeiten |
| Governance | Patchen als einziger Weg, Run-Evidence, Identitaet, keine Umgehung |

Das sind Prueffelder der Phase, nicht die Bewertung. Bewertet werden
ausschliesslich die zehn Kategorien aus dem Auditvertrag
(`docs/00-governance/audit-vertrag.md`) und aus `KATEGORIEN` in
`scripts/audit_bericht.py`: Auftragstreue, Produktvision, Doku und Stand,
Korrektheit, Mechanische Erzwingung, Kein Parallelsystem, Belege, Sicherheit und
Identitaet, Wartbarkeit, Lieferfaehigkeit. Ein Bericht mit anderen Kategorienamen
wird von `scripts/audit_pruefen.py` mit `Kategorie fehlt` abgelehnt.

## Schwelle

PR und Merge werden nur freigegeben, wenn alle vier Bedingungen gelten:

1. Mittelwert der zehn Kategorien mindestens `8.00`; die Zahl steht als
   Konstante `PR_SCHWELLE`/`MERGE_SCHWELLE` in `scripts/audit_bericht.py`.
2. Keine Kategorie unter `7.00`.
3. Kein offener Punkt der Schwere P0 oder P1.
4. Alle Auftraege des vorherigen Audits sind erledigt.

Jede verfehlte Bedingung ist eine Sperre, keine Empfehlung. Ein Audit ohne
erfuellte Schwelle liefert Umsetzungsauftraege; der naechste Audit prueft sie
zuerst.

## Auftragsformat

Jeder Auftrag ist eine Zeile `- A-NN: …` mit was, wo (Pfad) und wie, plus
Abnahmekriterium. Verlangt sind ein Pfad oder Dateiname und ein Beleg in
Backticks auf das Kommando, dahinter `Exit <n>`, also etwa:
`Beleg: <kommando> Exit 0`. `scripts/audit_bericht.py` prueft beides
(`AUFTRAG`, `KONKRET`, `BELEGT`) und blockt ohne sie.

Ein Auftrag ohne pruefbares Abnahmekriterium ist ungueltig. Auftraege werden
nicht stillschweigend gestrichen; ein verworfener Auftrag braucht einen Beleg
im Ledger.

## Freigabe in der VM

Der Audit laeuft als eigener Sub-Agent in derselben VM wie der Arbeitsbaum. Er
ist der Einzige, der die Freigabedatei setzt:

- Schwelle erreicht: `: > COMMIT.OK` im Wurzelverzeichnis, leer, ohne Inhalt.
  Das ist die Freigabe fuer Commit, PR und Merge dieses Arbeitsstands.
- Schwelle verfehlt: keine Datei, kein leerer Platzhalter, nur Auftraege.
- Nach dem Commit entfernt der Main-Agent die Datei wieder; sie ist
  gitignored und kein Dauerzustand.
- Der Main-Agent legt `COMMIT.OK` nie selbst an. Ein Marker ohne
  Audit-Bericht ist ein Regelverstoss, kein Freifahrtschein.

Der `pre-commit`-Hook prueft `Status.0`, fehlendes `Status.1` und genau diese
leere Datei. Ohne Audit gibt es keinen Commit.

## Ledger

| Punkt | Phase | Status | Beleg |
|---|---|---|---|
| K1 Rollback bei jeder Abbruchart | 2 | erledigt | `patch_tx` faengt `BaseException`, Rollback verifiziert |
| K2 fehlende Patchdatei liefert Report | 2 | erledigt | `patch_tx` laedt im `try`, Test `test_fehlende_patchdatei_liefert_report` |
| W1 fehlende FTS-Tabelle | 2 | erledigt | `search_db._fts_tabelle`, Test `test_fts_tabelle_fehlt_wird_neu_aufgebaut` |
| W2 ehrliche Zaehlung | 2 | erledigt | `_abschluss` zaehlt nur `ok`, `planned_paths` getrennt |
| W3 Rollback verifiziert | 2 | erledigt | Hashpruefung in `_zurueck` |
| W4 TOCTOU | 2 | erledigt | `_pruefe_vor_wirkung` vor jedem Schreiben |
| W5 Journal im Git-Verzeichnis | 2 | erledigt | `_journal_standard` |
| W6 strikte Pfadnormalisierung | 2 | offen | `host/.` wird zusammengefasst, nicht abgelehnt |
| W7 contracts-Existenz | 2 | offen | `contracts` wird nicht gegen den Baum geprueft |
| Lock gegen parallele Patches | 2 | offen | kein Dateilock, nur Hash-Rennen |
| CRLF-Meldungen im Diff | 2 | offen | Zeilenenden werden nicht gemeldet |
| TEXT_LIMIT im Suchindex | 2 | offen | feste 4000 Zeichen |
| Hardlink-Erkennung | 2 | offen | harte Links werden nicht erkannt |

## Audit-Protokoll

Der Audit-Agent liefert in dieser Reihenfolge: Nutzeraufgabe, Ergebnis des
letzten Audits, zehn Kategorien mit Punktwert und Beleg, Gesamtnote, Schwelle
und Entscheidung, danach ausschliesslich die Umsetzungsauftraege. Der Bericht
geht in den Chat; das Ledger wird nur bei Statusaenderung per Patch
nachgezogen.
