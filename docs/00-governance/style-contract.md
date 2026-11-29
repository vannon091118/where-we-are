# Style Contract — Spieltexte

Dieser Vertrag regelt alle Texte, die der Spieler liest: UI, Menü, Onboarding, Bewohner-Dialoge, Events, Error-Logs, Hinweise, Tooltips. Er gilt nicht für technische Dokumente (`CLAUDE.md`, `AGENTS.md`, `scripts/`, `simcore/`, `host/` C-Code, Preflight-Berichte).

## Grundsatz

Die Spielsprache ist die Sprache der Siedlung. Sie kennt keine Ticks, Hashes, Commands, APIs, Renderpuffer, IDs, Frames, GPUs oder Abkürzungen. Techniksprache bleibt in den technischen Dokumenten. Spiel und Techniksprache werden nicht vermischt.

## Ton pro Kontext

| Kontext | Ton | Beispiel |
|---------|-----|----------|
| Tutorial / Onboarding | Mysteriös, lore-aufbauend, spannend, direkt | „Die Siedlung war schon hier, bevor Sie kamen.“ |
| Bewohner-Dialoge | Trottelig, ironisch, humorvoll | „Er kaut an einem leeren Brotsack.“ |
| Bewohner-Dialoge (gebildet) | Je nach Bildung angepasst | Unterschiedliche Wortwahl je Herkunft des Sprechers |
| UI / Menü / Onboarding | Kurz, klar, kein Technikjargon | „Neues Leben“, „Laden“, „Arbeit“ |
| Error-Logs / Hinweise (für den Spieler) | Verstehen, nicht beschuldigen | „Es fehlt Material im Lager.“ |

## Regeln

1. **Keine technischen Begriffe im Spieltext.** Verbotene Wörter (unabhängig von Groß-/Kleinschreibung): `Tick`, `Hash`, `Command`, `simcore`, `ID`, `Frame`, `Renderpuffer`, `GPU`, `FPS`, `API`, `Engine`, `Kernel`, `Debug`, `Log`, `Root`, `Patch`, `Build`, `Client`, `Server`, `Socket`, `Byte`, `Pixel` (außer als reiner Farbwert in der UI), `JSON`, `C11`, `C-ABI`, `Raylib`.
2. **Keine Dubletten.** Ein identischer Spieltext erscheint nur einmal im gesamten Dokumentensatz.
3. **Keine Widersprüche.** Zwei Spieltexte dürfen nicht dasselbe Ding unterschiedlich benennen.
4. **Struktur in `content/strings.json`.** Jeder Eintrag braucht `id`, `context` und `text`. Jeder Platzhalter in `text` muss in `placeholders` dokumentiert sein.
5. **Platzhalter beschreiben Inhalt, nicht Technik.** `{speed}` ist „Geschwindigkeit“, nicht „Tick-Faktor“. `{amount}` ist „Menge“, nicht „Integer-Wert“.

## Durchsetzung

`python scripts/style_check.py` prüft alle Spieltexte gegen diesen Vertrag.
- Exit 0: sauber
- Exit 1: Verstöße aufgelistet, kein Commit erlaubt

Vor jedem Commit muss das Skript PASS melden, genau wie Preflight.
