# Sprachplan: Prozess und Spiel trennen

**Status: P0 bis P3 gebaut und geprüft. P4 und P5 laufen.** Der Preflight
ist PASS: AUS-011 deckt die zwei Render-Blockaden maschinell (Toolchain im PATH
oder frischer contentDigest), nicht durch die Sprache. Der Render-Beleg bleibt alt
(`4a1b...` gegen `75a3...`); eine frische Bindung macht die Ausnahme unnötig. Die Entscheidungen E-01 bis E-03 sind mit dem Auftrag „alles
erarbeiten“ erteilt und im [Audit-Register](audit-register.md) festgehalten.

## Zielbild

Der Baum hat heute eine Wortliste und den Anspruch, mehr zu sein. Der
[Style-Contract](../00-governance/style-contract.md) verbietet technische
Begriffe im Spieltext; geprüft wird das von einem Skript, das niemand aufruft
und das Widersprüche behauptet, ohne sie zu suchen. Dieses Vorhaben ersetzt die
Attrappe durch einen Motor mit drei Eigenschaften:

1. **Semantik statt Wortliste.** Jeder Spieltext wird als Folge von Rollen
   erkannt und gegen ein festes Satzmuster seines Kontexts geprüft.
2. **Zwei Register, eine Grenze.** Spieltext lebt in genau einer Quelle.
   Prozessdokumente beschreiben diese Quelle, sie duplizieren sie nicht.
3. **Sprache als Daten.** Die Grammatik steht in einer Config, nicht im Code.
   Ein weiteres Ziel ist ein neuer Profilblock, keine Codeänderung.

## Die zwei Register

| Register | Wer liest es | Erlaubt | Verboten |
|---|---|---|---|
| Spiel | der Spieler im Bild | Spiellexikon, feste Satzmuster, typisierte Platzhalter | Prozessvokabular, freie Prosa, untypisierte Platzhalter |
| Prozess | der Entwickler im Vertrag | Techniksprache, Begründungen, Belege | Spieltext als zweite Quelle, Widerspruch zur Quelle |

Die Trennung ist keine Stilfrage, sondern eine Eigentumsfrage:
`content/strings.json` besitzt den Text, `docs/11-interfaces/string-matrix.md`
besitzt die Prozesssicht darauf, `config/sprachmuster.json` besitzt die
Grammatik. Keine Datei führt die Wahrheit einer anderen.

## Config-Aufbau

`config/sprachmuster.json` trägt alles Sprachliche. Der Motor kennt kein
Deutsch; er kennt Rollen, Formen und Grenzen.

```json
{
  "version": 1,
  "sprache": "de",
  "register": { "spiel": { "verboteneWoerter": ["tick"], "verboteneZeichen": ["!"], "flexionsendungen": ["en", "s"] } },
  "platzhalter": { "name": { "form": "NP", "numerus": "unbekannt", "genus": "unbekannt", "kasus": "unbekannt" } },
  "struktur": { "makros": { "NP": "…", "WERT": "…", "INHALT": "…", "PP": "…" }, "wortarten": ["NOMEN", "VFIN"] },
  "kontexte": [ { "id": "label", "praefixe": ["ui.hud."], "muster": [["NP"]] } ],
  "inventar": { "dateien": ["host/world_hud.c"] },
  "sprachen": { "de": { "endungen": { "NOMEN": ["ung"] }, "lexikon": { "ist": "KOPULA" } } },
  "selbsttest": [ { "kontext": "label", "pass": ["Tag {day}"], "fail": ["Tag: {day}:"] } ]
}
```

`register` führt die Verbotsliste mit ihren Flexionsendungen, `endungen` taggt
unbekannte Wörter, `lexikon` schließt die geschlossenen Wortarten, `kontexte`
ordnet jedem ID-Präfix eine geschlossene Musterliste zu. Ein Wort im Spieltext,
das in keinem der beiden steht, ist ein Befund und keine Vermutung.

## Satzmuster

Deutsch ist der Proof, weil die vorhandenen Texte diese Muster erfüllen. Die
Muster sind je Kontext eine geschlossene Menge; ein Text außerhalb der Menge
blockiert.

| Kontext | Erlaubte Folge | Beispiel aus der Quelle |
|---|---|---|
| Knopf | NP, Infinitiv, Adverb, Nomen plus Infinitiv | `Neues Leben`, `Laden`, `Zeit anhalten` |
| Label | NP, Nomen plus Wert, Wert plus Nomen, Negation plus NP | `Tag {day}`, `{count} Bürger`, `keine Stätte` |
| Schlagzeile | NP oder NP plus Partizip, Doppelpunkt, Inhalt | `Lieferung eingetroffen: {amount} {resource}` |
| Meldung | Subjekt, finites Verb, optional Objekt | `Die Stätte ist ein Lager.` |
| Hinweis | Expletiv, finites Verb, Subjekt, Angabe | `Es fehlt Material im Lager.` |
| Frage | W-Wort oder finites Verb zuerst, danach Subjekt und Objekt | Selbsttest: `Was fehlt?` |

Der Unterschied zwischen Behauptung und Prüfung ist der Selbsttest: die
Negativbeispiele in der Config müssen durchfallen. Ein Motor, der nur
Positivfälle kennt, ist die nächste Attrappe.

## Übersetzungs-Naht

Ein neues Ziel ist ein Block unter `sprachen`, kein Eingriff in den Motor:
Endungen, Lexikon und Muster werden je Sprache deklariert. Die
Rollen (Subjekt, Prädikat, Objekt, Wert) bleiben gleich, weil sie die Bedeutung
tragen und nicht die Reihenfolge. Platzhalter tragen Form, Numerus, Genus und
Kasus, damit eine Zielsprache sie beugen kann. Wo Genus heute unbekannt ist,
steht das ausdrücklich da und wird ein Befund; geraten wird nicht.

Vorbild ist der Schnitt aus ICU MessageFormat und CLDR: Muster und Lokaldaten
sind getrennt, Plural- und Genusregeln sind Daten. Für die Wortart dient der
regelbasierte Ansatz aus HanTa und `pattern.de` als Vorbild: geschlossene
Wortarten als Lexikon, offene Wörter über Endungen. Kein Modell, keine neue
Abhängigkeit, kein Download im Prüflauf.

## Ratschenlogik

Ein Befund ist entweder neu oder durch eine Ausnahme gedeckt. Neu blockiert. Gedeckt ist
namentlich, befristet und einem Eigentümer zugeordnet; nach Ablauf blockiert er
wieder. Ein Eintrag, der auf keinen Befund mehr zeigt, blockiert ebenfalls,
damit die Liste nicht still verrottet. Nichts wird übersprungen, alles wird
gezählt. Die Freigabe einer Frist ist eine Entscheidung, kein Nebeneffekt.

## Phasen

| Phase | Inhalt | Abnahme |
|---|---|---|
| P0 | Config, Tagger, Chunker, Matcher, Selbsttest | Selbsttest grün, alle Quelltexte klassifiziert |
| P1 | Platzhaltertypen, String-Matrix vollständig | Matrix mengengleich zur Quelle |
| P2 | Aufruf im Preflight, Befunddatei, Ratschenlogik | zwei Läufe ohne neuen Befund |
| P3 | Style-Contract, Config-Vertrag, Audit-Register | Index, Doc-IDs, Budgets grün |
| P4 | Gegenprüfung durch den Auditor | jeder Rest als Audit-ID mit To-do |
| P5 | Belege | Berichte nennen, nichts behaupten |

## Dateien und Budgets

| Datei | Rolle | Grenze |
|---|---|---|
| `config/sprachmuster.json` | Grammatik, Lexikon, Muster, Selbsttest | JSON, keine Zeilengrenze |
| `config/sprach-befunde.json` | Befunde mit Ausnahme, Frist und Pruefumfang | JSON |
| `scripts/sprach_lexik.py` | Tokenizer und Tagger | unter 290 Codezeilen, unter 15 Kommentarzeilen |
| `scripts/sprach_muster.py` | Chunker und Matcher | wie oben |
| `scripts/style_check.py` | einziger Einstieg, Bericht | unter 338 Codezeilen |
| `docs/11-interfaces/string-matrix.md` | Prozesssicht | unter 288 nichtleeren Zeilen |
| `docs/11-interfaces/sprachmuster.md` | Config-Vertrag | unter 288 nichtleeren Zeilen |

Neue Dateien starten nicht in der Hotzone; die Grenzen stehen in
`config/loc-limits.json`. Ein Kalibrierlauf ist ein eigener Schritt und wird
hier nicht benutzt, um eine Grenze zu verschieben.

## Gebaut

| Datei | Rolle | Beleg |
|---|---|---|
| `config/sprachmuster.json` | Register, Kontexte, Muster, Lexikon, Selbsttest | Selbsttest im Stilbericht |
| `config/sprach-befunde.json` | 50 Befund-Ausnahmen, 425 Einzeltexte | `artifacts/style-report.md` |
| `scripts/sprach_lexik.py` | Tokenizer und regelbasierter Tagger | Selbsttest des Motors |
| `scripts/sprach_muster.py` | Satzmuster-Matcher mit vier Strukturmakros | 34 Quelltexte klassifiziert |
| `scripts/sprach_pruefung.py` | Quelle, Prozesssicht, Inventar, Ratsche | Preflight-Abschnitt `## Sprachbefunde` |
| `scripts/sprach_matrix.py` | spaltenweiser Matrixabgleich | sechs Spalten, doppelte Zeile blockiert |
| `scripts/sprach_inventar.py` | Literalscanner und Dublettenzähler | 32 Dateien, 425 Befunde |
| `scripts/style_check.py` | Einstieg und Bericht | Exit 0, 0 Blockaden, 0 offene Befunde, 50 Befund-Ausnahmen |
| `docs/11-interfaces/string-matrix.md` | 34 Zeilen, mengengleich | Matrix-Prüfung blockiert Abweichungen |

The engine proves structure and coverage, not world truth. Ein grüner
Stilbericht ist kein Spiel und kein Bild.

## Nicht-Ziele

- Keine Änderung an `host/`-C-Strings in diesem Paket. Die HUD-Befunde brauchen
  nach Regel 8 ein Bild aus der Engine und ein eigenes Paket.
- Keine Arbeit an der Vorschau ohne Quelle und Render (D-75, AUS-007).
- Keine weitere Sprache, kein Pluralmodell, keine Genusdaten für alle Nomen.
- Keine neuen Abhängigkeiten, kein Commit ohne Freigabe.

## Prüfungen

Ein Lauf zählt nur mit Bericht. Für dieses Paket: `python scripts/style_check.py`
meldet PASS mit 0 Blockaden, `python scripts/preflight.py` zweimal mit demselben
PASS-Bericht, kein Marker-Treffer aus den Audit-Kennungen. Der Baum war vor
diesem Paket nicht grün; der Lauf ist PASS: AUS-011 deckt die zwei Render-Blockaden
maschinell (Toolchain oder frischer Beleg); der Render-Beleg bleibt alt und wird
hier nicht durch eine Neubindung ohne Bild ersetzt.
