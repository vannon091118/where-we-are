# Sprachmuster: Config-Vertrag

Diese Datei beschreibt den Aufbau von `config/sprachmuster.json` und
`config/sprach-befunde.json`. Sie ist der Vertrag zwischen Grammatikdaten und
Motor; der Motor selbst steht in `scripts/sprach_lexik.py`,
`scripts/sprach_muster.py` und `scripts/sprach_pruefung.py`.

## Aufbau

```json
{
  "version": 1,
  "sprache": "de",
  "register": { "spiel": { "verboteneWoerter": [], "verboteneZeichen": [] } },
  "platzhalter": { "name": { "form": "NP", "numerus": "unbekannt", "genus": "unbekannt", "kasus": "unbekannt" } },
  "struktur": { "makros": { "NP": "…", "WERT": "…", "INHALT": "…", "PP": "…" } },
  "kontexte": [ { "id": "label", "praefixe": ["ui.hud."], "muster": [["NP"]] } ],
  "inventar": { "dateien": ["host/world_hud.c"] },
  "sprachen": { "de": { "endungen": {}, "lexikon": {} } },
  "selbsttest": [ { "kontext": "label", "pass": ["Tag {day}"], "fail": ["Tag: {day}:"] } ]
}
```

Jeder Schlüssel ist Pflicht. Eine Sprache ohne Profil, ein Kontext ohne Muster
oder Präfix und ein Platzhalter ohne Form, Numerus, Genus und Kasus blockieren.

## Rollen und Strukturmakros

Der Motor kennt vier Makros; sie sind Syntax und sprachunabhängig:

| Makro | Bedeutung |
|---|---|
| `NP` | Artikel und Adjektive, danach genau ein Nomen |
| `WERT` | Platzhalter, Zahl oder Nominalphrase |
| `INHALT` | eine oder mehrere Werten |
| `PP` | Präposition und Nominalphrase |

Alles andere in einem Muster ist eine Wortart. Ein angehängtes `?` macht den
Teil optional. Die Wortartenliste steht unter `struktur.wortarten`; sie ist die
geschlossene Menge, die der Tagger vergibt.

## Sprachprofil

`sprachen.<code>` trägt alles, was eine Sprache ausmacht:

- `lexikon`: geschlossene Wortarten und die offenen Wörter des Korpus. Ein
  fehlendes Wort ist ein Befund, keine Vermutung.
- `endungen`: Regeln für unbekannte Wörter, geordnet von Verb über Adjektiv zu
  Nomen. Die erste passende Endung gewinnt.
- `flexionsendungen` der Verbotsliste: Suffixe, die eine flektierte Form auf
  das Registerwort zurückführen (`Ticks` auf `Tick`).

## Kontexte und Muster

Ein Kontext ist eine ID, eine Liste von ID-Präfixen und eine geschlossene Menge
von Mustern. Der Kontext eines Textes wird über sein ID-Präfix bestimmt. Ein
Präfix ohne Kontext und ein Text ohne Kontext blockieren; es gibt keinen
Sammelkontext „sonst“.

Deutsch ist der Proof: die 34 Einträge der Quelle erfüllen genau diese Muster.
Die Matrix wird in allen sechs Spalten geprüft: ID, Kontext, Text, Platzhalter,
Typen und Status.

## Platzhalter

Jeder Platzhalter trägt `form`, `numerus`, `genus` und `kasus`; `form` ist eine
der drei Formen `ZAHL`, `WORT`, `NP`. `bedeutung` ist Freitext für den Menschen,
kein Prüffeld. Unbekannte Flexionsdaten werden als `unbekannt` geführt und als
offener Befund gemeldet; sie werden nicht geraten. Ein Name außerhalb von
`[a-z_]+` macht den Platzhalter kaputt und blockiert. Eine Zielsprache kann daraus Beugung ableiten, sobald die Daten
entschieden sind.

## Selbsttest

`selbsttest` ist die Abnahme des Motors gegen sich selbst. Jeder Eintrag nennt
einen Kontext, mindestens einen Positivfall und mindestens einen Negativfall.
Ein Positivfall muss ohne Befund durchgehen, ein Negativfall muss scheitern.
Fehlt ein Negativfall, ist der Selbsttest unvollständig und blockiert.

## Ein weiteres Ziel

Ein neues Ziel ist ein Block unter `sprachen`. Endungen, Lexikon und Muster werden dort deklariert; der Motor bleibt unverändert. Die Rollen
tragen die Bedeutung, die Muster die Reihenfolge. Wer für eine Sprache Muster
aus einer anderen kopiert, hat die Reihenfolge nicht verstanden.

## Befundkatalog

`config/sprach-befunde.json` ist die Ratsche. Jeder Eintrag nennt `regel`,
`pfad`, `anzahl`, `eigentuemer`, `grund`, `ablauf` und `audit`. Der Lauf
blockiert, wenn ein Befund neu ist, seine Anzahl sich ändert, sein Eintrag keinen
Fund mehr hat oder die Frist abgelaufen ist. Die Audit-IDs stehen im
[Audit-Register](../09-planning/audit-register.md).

## Was der Motor nicht ist

Er ist kein Parser für beliebige deutsche Sätze, keine Übersetzung und keine
Stilbewertung. Er prüft die Muster, die im Spiel vorkommen, und er blockiert,
wenn ein Text aus dem vereinbarten Bauplan fällt. Alles Weitere ist Inhalt und
bleibt beim Owner.

## Flexion und Zählung

Numerus, Genus und Kasus verlangt die Prüfung nur für `NP` und `WORT`. Zahlen
flektieren nicht, `ZAHL` braucht deshalb kein Genus; ein fehlendes Feld wäre
dort eine erfundene Anforderung (AUDIT_XXX_013). Die sechs Wort-Platzhalter
tragen entschiedene Werte.

Der Scanner zieht Aussagen bis zur Klammer- beziehungsweise Backtick-Balance
zusammen. Mehrzeilige C-Aufrufe und JS-Templates werden dadurch gefunden; ein
Literal mit Zeilenumbruch vergleicht der Motor noch nicht mit der Quelle
(AUDIT_XXX_030, AUDIT_XXX_032).

Dubletten zählt der Motor je Datei und zusätzlich über alle Dateien hinweg als
`inventar.dublette:*`. Die 50 Befund-Zeilen sind durch AUS-007 und AUS-031 gedeckt
(AUDIT_XXX_031); die 9 Widerrufs-Einträge stehen getrennt in `config/sprach-ausnahmen.json`.

## Ausnahmen

`config/sprach-ausnahmen.json` hält jede Ausnahme mit genau drei Gründen, dem
Prüfumfang, dem Ersatzbeleg, dem Ablauf und dem Widerruf. Der Lauf blockiert,
wenn ein Feld fehlt, ein Grund leer ist, eine Ausnahme abgelaufen ist, ein
Befund auf eine fremde Ausnahme zeigt oder ein Eintrag in
[ausnahmen](../09-planning/ausnahmen.md) fehlt. Befunde mit gültiger Ausnahme
zählen nicht als offen, bleiben aber mit Anzahl und ID im Bericht.

## Synthetische Locale

`scripts/sprach_locale.py` leitet aus der deutschen Config eine Locale ab:
Register, Ausnahmen und Lexikon werden nach derselben Regel verfremdet, Muster
und Platzhalter bleiben. Jeder Selbsttest muss in beiden Profilen dasselbe
Urteil liefern. Das belegt die Config-Naht; es ist ausdrücklich keine Sprache
(AUDIT_XXX_017).
