# Style Contract — Spieltexte

Dieser Vertrag regelt alle Texte, die der Spieler liest: UI, Menü, Onboarding,
Bewohner-Dialoge, Events, Hinweise, Tooltips. Er gilt nicht für technische
Dokumente (`CLAUDE.md`, `AGENTS.md`, `docs/`, `scripts/`, C-Code,
Preflight-Berichte). Deren Sprache ist Prozesssprache und folgt der
Technikdokumentation.

## Zwei Register

| Register | Quelle | Erlaubt | Verboten |
|---|---|---|---|
| Spiel | `content/strings.json` | Spiellexikon, feste Satzmuster, typisierte Platzhalter | Prozessvokabular, freie Prosa, untypisierte Platzhalter |
| Prozess | `docs/11-interfaces/string-matrix.md` | Techniksprache, Begründungen, Belege | Spieltext als zweite Quelle, Widerspruch zur Quelle |

Die Grenze ist eine Eigentumsfrage: die Quelle besitzt den Text, die Matrix
besitzt die Prozesssicht, `config/sprachmuster.json` besitzt die Grammatik.
Keine Datei führt die Wahrheit einer anderen.

## Grundsatz

Die Spielsprache ist die Sprache der Siedlung. Sie kennt keine Ticks, Hashes,
Commands, APIs, Renderpuffer, IDs, Frames, GPUs oder Abkürzungen.
Techniksprache bleibt in den technischen Dokumenten. Spiel und Techniksprache
werden nicht vermischt.

## Ton pro Kontext

| Kontext | Ton | Beispiel |
|---------|-----|----------|
| Tutorial / Onboarding | Mysteriös, lore-aufbauend, spannend, direkt | „Die Siedlung war schon hier, bevor Sie kamen.“ |
| Bewohner-Dialoge | Trottelig, ironisch, humorvoll | „Er kaut an einem leeren Brotsack.“ |
| Bewohner-Dialoge (gebildet) | Je nach Bildung angepasst | Unterschiedliche Wortwahl je Herkunft des Sprechers |
| UI / Menü / Onboarding | Kurz, klar, kein Technikjargon | „Neues Leben“, „Laden“, „Arbeit“ |
| Error-Logs / Hinweise (für den Spieler) | Verstehen, nicht beschuldigen | „Es fehlt Material im Lager.“ |

## Satzbau

Der Kontext eines Textes folgt aus seiner ID. Jeder Kontext hat eine
geschlossene Menge erlaubter Satzmuster; ein Text außerhalb der Menge blockiert.
Die Muster stehen in `config/sprachmuster.json`, nicht im Code.

| Kontext | Präfix | Erlaubte Folge |
|---|---|---|
| Knopf | `ui.main.` | Nominalphrase, Infinitiv, Adverb, Nomen plus Infinitiv |
| Label | `ui.sim.`, `ui.hud.`, `ui.site.` | Nominalphrase, Wert, Negation, Doppelpunktform |
| Schlagzeile | `ui.population.`, `ui.knowledge.`, `ui.logistics.`, `ui.social.`, `ui.security.` | Kopf, optionaler Zustand, Doppelpunkt, Inhalt |
| Meldung | `ui.event.`, `ui.dialog.` | Subjekt, finites Verb, optionales Objekt |
| Hinweis | `ui.hint.`, `ui.error.` | Expletiv, finites Verb, Subjekt, optionale Angabe |
| Frage | `ui.question.` | W-Wort oder finites Verb zuerst, danach Subjekt und Objekt |

## Config und Motor

`config/sprachmuster.json` trägt vier Dinge: das Register mit den verbotenen
Wörtern, die typisierten Platzhalter, die Kontexte mit ihren Mustern und ein
Sprachprofil je Zielsprache. Das Profil enthält Lexikon und Endungsregeln; die Verbotsliste führt ihre eigenen Flexionssuffixe. Der Motor kennt Wortarten, vier Strukturmakros (Nominalphrase, Wert, Inhalt,
Präpositionalphrase) und die Muster. Deutsche Schriftzeichen und die Annahme
„großgeschrieben heißt Nomen“ bleiben im Tagger; ein Ziel mit anderer Schrift
braucht dort einen Eingriff, nicht nur einen Config-Block.

Ein neues Ziel ist ein neuer Block unter `sprachen`, kein Eingriff in den Motor.
Der Config-Vertrag steht in [sprachmuster](../11-interfaces/sprachmuster.md).

## Regeln

1. **Keine technischen Begriffe im Spieltext.** Die Liste steht in
   `config/sprachmuster.json` unter `register.spiel.verboteneWoerter`. Sie
   enthält mindestens die Wörter aus D-67 und dem Darstellungsvertrag; `Kern`,
   `Site` und `Gate` gehören dazu. Komposita, deren Kopf ein Registerwort ab vier
   Zeichen ist (`Tickzahl`, `Kernhaus`, `Simulationsschritt`), gelten als Treffer.
2. **Keine Dubletten.** Ein identischer Spieltext erscheint genau einmal in der
   Quelle. Die Prozessdokumentation darf ihn zitieren, sie führt ihn nicht als
   zweite Quelle. Diese Fassung ersetzt die unscharfe Formel vom gesamten
   Dokumentensatz.
3. **Keine Widersprüche.** Die String-Matrix wird zeichengleich gegen die Quelle
   geprüft. Eine fehlende, zusätzliche oder abweichende Zeile blockiert.
4. **Struktur in `content/strings.json`.** Jeder Eintrag braucht `id`, `context`
   und `text`. Jeder Platzhalter im Text muss im Eintrag und im globalen
   Typblock stehen.
5. **Platzhalter beschreiben Inhalt, nicht Technik.** `{speed}` ist
   „Geschwindigkeit“, nicht „Tick-Faktor“. `{amount}` ist „Menge“, nicht
   „Integer-Wert“.
6. **Jedes Wort ist bedeckt.** Ein Wort im Spieltext, das weder im Lexikon noch
   über eine Endungsregel bestimmbar ist, blockiert. Ein großgeschriebenes
   Unbekanntes gilt als Nomen; diese Annahme steht als AUDIT_XXX_019 offen und
   wird nicht als semantische Garantie ausgegeben.

## Durchsetzung

`python scripts/style_check.py` prüft Quelle, Prozesssicht, Inventar und
Selbsttest und schreibt `artifacts/style-report.md`:

- Exit 0: keine Blockade, offene Befunde werden gezählt und genannt
- Exit 1: Verstoß, Bericht mit Datei, ID und Befund

Der Preflight ruft denselben Motor über `scripts/sprach_pruefung.py` auf. Ein
Sprachverstoß ist damit ein Preflight-Block, keine Empfehlung.

**Ratsche.** Ein Befund ist neu oder eingefroren. Neu blockiert. Eingefroren
steht in `config/sprach-befunde.json` mit Regel, Pfad, Anzahl, Eigentümer,
Grund, Ablauf und Audit-ID; fehlt eines dieser Felder oder ist die Audit-ID
falsch geformt, blockiert der Lauf. Ändert sich die Anzahl, verschwindet der Befund oder
läuft die Frist ab, blockiert der Lauf; die Liste wird korrigiert, nicht
ignoriert. Ein Eintrag ohne Fund ist ein Fehler, kein Freibrief.

**Reichweite.** Geprüft werden die Quelle, die Matrix und 32 Dateien, die
Spieltext zeichnen. In C-Dateien sind das Zeichenliterale in Text- und
Formataufrufen, in JavaScript die Textsenken. Nicht geprüft sind HTML-Attribute
außerhalb der Senken, die Prozessausgabe (`ui_dump.c`, `m32_io.c`,
`save_check.c`) und weitere Sprachen; mehrzeilige C-Aufrufe erfasst der Scanner
seit AUDIT_XXX_030. Die Zähler sind eine Untergrenze; offen bleiben
AUDIT_XXX_016 und AUDIT_XXX_019, erledigt sind 015 und 017.

## Grenzen

Der Motor prüft Struktur, Lexikon, Register und Quellentreue. Er prüft nicht, ob
ein Satz in der Welt wahr ist, ob ein Ton zur Szene passt oder ob eine
Übersetzung gut klingt. Ein grüner Lauf ist eine Aussage über Form, nicht über
Inhalt.

Visuelle Änderungen an Spieltexten brauchen weiterhin ein Bild aus der Engine;
der Nachweis über den Stilbericht allein genügt nicht.
