# Ausnahmen: begründet, befristet, widerrufbar

Eine Ausnahme ist kein Aufschub. Sie nennt genau drei unabhängige Gründe, den
Prüfumfang, den Ersatzbeleg, ein Ablaufdatum und ein **maschinell ausgewertetes**
Widerrufskriterium. Verbindliche Fassung ist `config/sprach-ausnahmen.json`;
diese Datei wird daraus erzeugt (`python3 scripts/ausnahmen_doku.py`).

Der Preflight validiert jede Ausnahme selbst und wertet das Widerrufskriterium
pro Eintrag aus. Ein ausgelöstes Kriterium macht die Ausnahme ungültig, ihre
Blockade ungedeckt, und der Exitcode folgt ausschließlich der Zahl ungedeckter
Blockaden. LOC ist kein allgemeiner Ausnahmegrund; die eine LOC-Ausnahme ist befristet und auditiert (AUS-035).

Die 9 Widerrufs-Einträge in `config/sprach-ausnahmen.json` stehen neben 50
Befund-Zeilen in `config/sprach-befunde.json`: 5 decken Befund-Zeilen, 4 decken
Blockaden. Beide Zahlen sind verschiedene Mengen und werden getrennt benannt.

## Ausnahmen

## AUS-005: Prozesssprache im HUD

**Prüfumfang:** inventar.fremd und inventar.prozesswort fuer host/world_hud.c, gezaehlt bei jedem style_check-Lauf.

**Gründe:**
1. Die Literale liegen im C-Host und werden je Frame direkt gezeichnet; eine Umstellung braucht einen Engine-Lauf, der ohne Raylib-Toolchain nicht entsteht (AUS-011).
2. Die betroffenen Woerter bezeichnen Kernbegriffe, deren Ersatz eine Produktentscheidung im Content ist; ohne Quelle entstuende eine zweite Wahrheit neben content/strings.json.
3. Der Katalog blockiert jede neue Zeile und jede Erhoehung sofort; die Menge ist damit gedeckelt und wird bei jedem Lauf ausgewiesen.

**Ersatzbeleg:** Der Stilbericht nennt Anzahl und Audit-ID je Lauf; die String-Matrix listet jeden Text mit Kontext.

**Widerruf (maschinell, vollstaendig):** ausgeloest, sobald kein Katalogeintrag mehr auf die Ausnahme verweist. Dann entfaellt die Ausnahme; ein leerer Katalog ist der Beleg.

**Ablauf:** 2027-03-31.

## AUS-006: Prozesssprache in der Live-Rueckmeldung

**Prüfumfang:** inventar.fremd und inventar.prozesswort fuer host/live_actions.c und host/live_panels.c, je Lauf.

**Gründe:**
1. Die Meldungen entstehen im C-Host aus Kernzustaenden und sind ohne Engine-Lauf nicht sichtbar pruefbar (AUS-011).
2. Die Texte mischen Kernvokabular und Anzeige; eine Trennung braucht eine Quelle je Meldung, die der Content-Owner liefern muss.
3. Der Katalog deckelt jede neue Meldung; ein ungeprueftes Wachstum ist ausgeschlossen.

**Ersatzbeleg:** Stilbericht mit Anzahl und Audit-ID; Matrixeintraege fuer die betroffenen Kontexte.

**Widerruf (maschinell, vollstaendig):** ausgeloest, sobald kein Katalogeintrag mehr auf die Ausnahme verweist. Dann entfaellt die Ausnahme; ein leerer Katalog ist der Beleg.

**Ablauf:** 2027-03-31.

## AUS-007: Spieltexte in der Vorschau ausserhalb der Quelle

**Prüfumfang:** inventar.fremd, inventar.prozesswort und inventar.dublette fuer alle preview/-Dateien.

**Gründe:**
1. Die Texte gehoeren dem Owner Presentation; eine Umschreibung ohne Quelle und ohne Freigabe erzeugt eine zweite Wahrheit neben content/strings.json.
2. Ohne Engine-Bild (AUS-011) ist keine Sichtpruefung der 300+ Anzeigen moeglich; ungesehene Aenderungen waeren Blindflug.
3. Der Katalog blockiert jede neue Zeile und jede Erhoehung sofort; die Menge kann nicht unbemerkt wachsen.

**Ersatzbeleg:** Stilbericht je Lauf, Matrix mit Kontext je Text, js-kette mit Hash-Paritaet gegen den Kern.

**Widerruf (maschinell, vollstaendig):** ausgeloest, sobald kein Katalogeintrag mehr auf die Ausnahme verweist. Dann entfaellt die Ausnahme; ein leerer Katalog ist der Beleg.

**Ablauf:** 2027-03-31.

## AUS-008: Fremdtexte und Dubletten im C-Baum

**Prüfumfang:** inventar.fremd, inventar.prozesswort und inventar.dublette fuer alle host/-Dateien der Inventarliste.

**Gründe:**
1. Die Literale verteilen sich ueber mehr als zehn C-Dateien; eine Sammelaenderung ohne Kern-Neubau gefaehrdet die Hash-Paritaet in content/parity.json.
2. Die Texte sind teils ASCII-Umlaute in Speicher- und Rueckmeldungspfaden; der Ersatz braucht Quelle und Engine-Beleg.
3. Der Katalog deckelt jede neue Zeile; die eingefrorene Menge ist die Obergrenze.

**Ersatzbeleg:** Stilbericht je Lauf; js-kette belegt unveraenderte Kern-Hashes nach jeder Aenderung.

**Widerruf (maschinell, vollstaendig):** ausgeloest, sobald kein Katalogeintrag mehr auf die Ausnahme verweist. Dann entfaellt die Ausnahme; ein leerer Katalog ist der Beleg.

**Ablauf:** 2027-03-31.

## AUS-031: Dateiuebergreifende Dubletten

**Prüfumfang:** inventar.dublette:* ueber alle Inventardateien, je Lauf.

**Gründe:**
1. Die 29 Texte sind absichtlich identisch (dieselbe Anzeige an mehreren Orten); eine gemeinsame Quelle existiert noch nicht.
2. Zusammenfuehren ohne Quelle wuerde Zeichenketten erfinden und die Matrix-Bindung brechen.
3. Der Zaehler blockiert jede neue Dublette und jede Erhoehung sofort.

**Ersatzbeleg:** Stilbericht mit Anzahl; Matrix nennt die betroffenen Texte.

**Widerruf (maschinell, vollstaendig):** ausgeloest, sobald kein Katalogeintrag mehr auf die Ausnahme verweist. Dann entfaellt die Ausnahme; ein leerer Katalog ist der Beleg.

**Ablauf:** 2027-03-31.

## AUS-011: Render-Beleg nicht reproduzierbar; contentDigest ist neu gebunden

**Prüfumfang:** Paritaets- und Golden-Beleg sind frisch; geprueft wird nur der Render-Beleg (docs/09-planning/bilder/render-evidence.json) samt Bilddigests und Render-Gates.

**Gründe:**
1. Raylib und die Windows-Toolchain liegen nicht im Linux-Arbeitsbaum; ein Render-Lauf ist nicht ausfuehrbar.
2. Der contentDigest hasht content/-Dateien und wurde mit make parity und make golden neu gebunden; offen bleibt allein der Render-Beleg, dessen Bilddigests an die Referenzmaschine gebunden sind.
3. Ein neu geschriebener Render-Beleg ohne Engine waere eine Faelschung; Regel 8 verbietet die Behauptung einer Sichtpruefung.

**Ersatzbeleg:** make parity und make golden schreiben contentDigest 75a37ed4... aus dem aktuellen Inhalt; die Mutationsprobe aendert und restauriert ihn. String-Matrix, style_check und js-kette bleiben gruen.

**Widerruf (maschinell, vollstaendig):** ausgeloest, sobald wine, x86_64-w64-mingw32-gcc (alle) im PATH liegen oder der Render-Beleg denselben contentDigest traegt wie der Inhalt. Dann faellt die Begruendung 'kein Render-Beleg'.

**Ablauf:** 2027-03-31.

## AUS-012: Kein Graphify-Connector

**Prüfumfang:** Memory- und Graph-Abgleich fuer Architektur und Doku.

**Gründe:**
1. Im Projekt ist kein Graphify-Connector und kein Token konfiguriert; der MCP-Aufruf ist nicht moeglich.
2. Es fehlen .agents/ und graphify-out/; ohne Index gibt es keinen Bestand, den ein Abgleich pruefen koennte.
3. Ein erfundener Memory-Export waere keine Quelle, sondern eine Behauptung.

**Ersatzbeleg:** docs/INDEX.md und doc-id-contract pruefen Pfade und IDs bei jedem Preflight.

**Widerruf (maschinell, vollstaendig):** ausgeloest, sobald `graphify-out` existiert. Dann ist der Graphify-Abgleich moeglich.

**Ablauf:** 2027-03-31.

## AUS-033: DOM-Rendering und IndexedDB nicht im Lauf

**Prüfumfang:** DOM-Rendering, IndexedDB und die daran gebundenen UI-Pfade in preview/.

**Gründe:**
1. Node 24 stellt weder document noch indexedDB bereit; der Browserpfad ist ohne DOM-Runtime nicht ausfuehrbar.
2. Im Baum ist kein Browser oder Headless-Runner installiert; ein nachinstallierter Runner waere eine zweite Runtime mit Netzabhaengigkeit und kein Repo-Beleg.
3. Ein selbst geschriebener DOM-Shim pruefte den Shim, nicht den Code; der vorhandene Shim belegt nur den Speicherpfad, und der ist mit dem Platten-Store real ausgefuehrt.

**Ersatzbeleg:** js_kette fuehrt Module, Filter, Speichern/Laden gegen eine echte Datei und /api/game gegen den echten Handler aus; DOM-Aussagen werden nicht behauptet.

**Widerruf (maschinell, vollstaendig):** ausgeloest, sobald chromium, google-chrome, firefox (mindestens einer) im PATH liegen. Dann ist der Browserpfad ausfuehrbar.

**Ablauf:** 2027-03-31.

## AUS-035: LOC-Ausnahme Weltbild

**Prüfumfang:** LOC-Budget host/world_view.c: 367 Code-Zeilen, 15 Kommentarzeilen, bis 2027-03-31.

**Gründe:**
1. Die Datei ist Arbeitsstand eines laufenden visuellen Pakets (47f9baa); eine Aufteilung im selben Schritt mischt zwei Eigentuemer und zwei Abnahmen.
2. Ohne Raylib-Toolchain in dieser Umgebung ist ein C-Umbau nicht kompilierbar und nach Regel 8 nicht belegbar; ein blinder Umbau waere schlechter als die befristete Ausnahme.
3. Die Ausnahme ist benannt, befristet und blockiert nach Ablauf; sie verschiebt keine globale Grenze und kein anderes Budget.

**Ersatzbeleg:** config/preflight.json Ausnahme host/world_view.c und Audit AUDIT_XXX_035 im Register.

**Widerruf (maschinell, vollstaendig):** ausgeloest, sobald `scripts/world_view_split.py` existiert. Dann ist das Weltbild geteilt und die Ausnahme entfaellt.

**Ablauf:** 2027-03-31.
