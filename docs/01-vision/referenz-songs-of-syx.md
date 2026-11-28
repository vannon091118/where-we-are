# Referenz: Songs of Syx

Was wir aus Songs of Syx (SoS) übernehmen und was nicht. Reine Referenz, keine
Simulationsregel: Zahlen aus SoS stehen hier als Vorbild, nicht als Vertrag.
Verbindlich für unsere Zahlen sind `content/` und die Verträge in `docs/`.

## Quellen

- Songs of Syx Wiki, Welt: <https://songsofsyx.com/wiki/index.php/World>
- Songs of Syx Wiki, Start: <https://songsofsyx.com/wiki/index.php/Songs_of_Syx>
- Steam-Leitfaden „Building Tips And Tricks": <https://steamcommunity.com/sharedfiles/filedetails?id=2917733394>
- Baulehre mit den vier Raumregeln (japanisch, gut bebildert):
  <https://ailvgames.com/2026/01/04/songs-of-syx-gameguide2>
- Wirtschaft und Arbeitskräfte: <https://game.lb-product.com/en/games/songs-of-syx/guides/songs-of-syx_economy-guide>
- Wohnformen und Privatsphäre: <https://medium.com/@gamejulsocial/songs-of-syx-building-tips-room-plans-7b98f7cde416>
- Raumdateien des Spiels (Mod-Dokumentation): <https://github.com/4rg0n/songs-of-syx-mod-example/blob/master/doc/config/room.md>
- Sicht und Baufläche, Spielerwunsch nach weiterem Zoom: <https://steamcommunity.com/app/1162750/discussions/2/594027571354641567/>
- Devlog zur nutzbaren weitesten Sicht und zum Raumbau: <https://songsofsyx.itch.io/songs-of-syx/devlog/170956/refinement-mod-support>
- Diskussion zu Raumintegrität und Umbau:
  <https://steamcommunity.com/app/1162750/discussions/0/4145068260011021224>
- Ziegeldächer als eigener Materialsatz (Mod „Bricks & Paving"):
  <https://mod.io/g/songsofsyx/m/bricks-paving>
- Dächer über Räumen, zwei Schichten: <https://steamcommunity.com/app/1162750/discussions/0/6297799348955934025>
- Kartengenerierung aus dem Weltkartenausschnitt, Landmarken:
  <https://songsofsyx.itch.io/songs-of-syx/devlog/102137/technology-awe-and-localization>
- Kachelwiederholung vermeiden durch Wahl je Feld (Texturen):
  <https://iquilezles.org/articles/texturerepetition>
- Gelände aus einem großen Blatt sampeln statt aus einer Kachel:
  <https://github.com/Myseri/TileGenerator>

## Bauen in Räumen

SoS baut nicht einzelne Möbel, sondern **Räume**: ein umschlossener Grundriss mit
Boden, Wänden, Eingang und Einrichtung. Erst der fertige Raum hat eine Funktion
(Lager, Werkstatt, Wohnung, Feld).

Vier Bedingungen machen einen Raum gültig:

1. **Ein Weg hinein.** Der Raum braucht einen Eingang; ohne Tür bleibt er tot.
2. **Zugangsfelder sind erreichbar.** Jedes Möbelstück hat Felder, auf denen
   jemand stehen muss. Diese Felder müssen über begehbaren Boden mit dem
   Eingang verbunden sein.
3. **Keine Inseln.** Begehbarer Boden darf nicht in getrennte Stücke zerfallen.
4. **Pflichteinrichtung.** Ein Lager ohne Kisten ist kein Lager, eine Werkstatt
   ohne Werkbank produziert nichts.

Weitere Beobachtungen:

- Zwischen zwei Räumen braucht es keine doppelte Wand; die Außenhülle trägt.
  Ein Loch in der Hülle senkt die „Unabhängigkeit" des Raums.
- Viele Türen senken die Privatsphäre. Wohnraum wird danach bewertet.
- Ein Raum lässt sich nachträglich erweitern („Refurnish"), statt einen zweiten
  daneben zu setzen. Zwei Räume in einer Hülle bleiben zwei Räume.
- Raumgröße ist ein Handel: große Räume sind platzsparend und leichter zu
  bilanzieren, kleine sind billiger, schneller gebaut und kürzer im Weg.
  Unfälle in großen Räumen treffen mehr Leute.
- Möbel haben Größenstufen; die Effizienz soll bei 100 % bleiben, statt in
  einen Nachteil zu laufen.
- Bauen geht über Planung: Grundriss setzen, Bau pausieren, später aktivieren.

Raumdateien im Spiel tragen unter anderem `FLOOR`, `WORK`, `SERVICE`,
`INDUSTRY.IN`/`INDUSTRY.OUT` (Verbrauch und Ertrag je Ressource), `DEGRADE_RATE`
und bei Feldern ein `INDOORS`-Kennzeichen (nur mit Wänden gültig).

## Arbeit, Wirtschaft, Logistik

- Arbeitsplätze hängen an Räumen, nicht an Personen. Der Spieler setzt
  Arbeiterzahlen je Raum und Beruf.
- Erfahrung kommt über viele Arbeiter im gleichen Beruf; Spezialisierung schlägt
  breite Streuung. Halb besetzte Räume sind der typische Fehler.
- Waren laufen nicht von selbst zum Verbraucher. Lagerhäuser sammeln im Umkreis
  und verteilen weiter; ohne Lager verrotten Vorräte und nichts erscheint in der
  Bilanz.
- Handel braucht zwei Gebäude: Ausfuhr- und Einfuhrdepot. Karren fahren sichtbar
  über die Weltkarte.
- Produktionsketten: Rohstoff, Verarbeitung, Fertigware. Jede Kette bricht am
  schwächsten Glied.
- Forschung ist ein Vorrat, der verfällt (Innovation, Knowledge). Wer nicht
  nachproduziert, verliert Boni und Wartung.

## Bevölkerung

- Zuwanderung ist steuerbar: Bewerber warten, der Spieler lässt eine bestimmte
  Zahl herein.
- Wohnformen staffeln Größe und Privatsphäre (kleine Wohnung bis Langhaus).
  Ein Haus beherbergt nur eine Art.
- Zufriedenheit entsteht aus Nahrung, Wohnen, Kultur, Sauberkeit und Arbeit;
  jede neue Welle Zuwanderer drückt sie kurzfristig.

## Weltkarte

- Die Welt besteht aus **Regionen** mit Grenzen. Jede Region hat Klima,
  Ressourcen, Bevölkerung, Betriebe, Armeen und Fraktionskontrolle.
- Beim Start wählt man die Hauptstadtregion; Klima entscheidet, was gedeiht.
- Regionen handeln, sind neutral, verbündet oder feindlich. Eroberung ist
  möglich, wenn die eigene Armee stark genug ist.
- „Havens" sind kleine Siedlungen einer Art; sie schließen sich einer Fraktion
  an, wenn deren Werte die Bedingungen erfüllen (Nahrung, Glaube, Ordnung,
  Bevölkerung). Der Fortschritt ist sichtbar.
- Verwaltungspunkte aus Verwaltungsgebäuden bezahlen Effizienz und Steuern;
  Steuernsenkung kostet Loyalität.
- Die Karte lebt sichtbar: Handelskarren, Wetter, Wachstum.

## Sicht und Baufläche

SoS-Spieler nennen den wichtigsten Grafikmangel selbst: die weiteste **detaillierte** Sicht passt kaum auf einen Tempel, zwei große Felder oder eine Werkstattkette — man kann die eigene Stadt beim Herauszoomen nicht mehr als Ganzes sehen. Die weiteste Stufe ist in SoS inzwischen eine vollwertige Baumansicht. Genau daraus folgt unsere Regel: die kleinste Stufe (20 %) zeigt die **ganze** Region, und ab 45 % bleibt die Kamera stehen, wo der Spieler plant.

Dächer sind in SoS Teil der Struktur (`walls and roof`, `ceiling`): ein Raum ist eine Hülle, kein offener Boden. Im weiten Blick liest man die Stadt deshalb als Baukörper. Wir übernehmen die Lesart, nicht die Bauregel: bei uns deckt das Dach nur die Darstellung, Wände, Tür und Einrichtung bleiben Sache des Kerns.

## Dächer, Materialien und Geländevarianten

SoS trennt Struktur (`walls and roof`) vom Material: Stein, Holz und „Fine" haben je eigene Wand- und Dachzeichnungen, Mods ergänzen weitere Materialsätze — etwa Ziegeldächer auf Lehmbasis („Bricks & Paving"). Spieler berichten zugleich, dass sich Dächer nicht über bestehende Räume bauen lassen: Dach und Raum sind zwei Schichten. Für uns folgt daraus ein Material- und Formensatz **je Raumart** (Stroh, Ziegel, Schindel), und die Dachschicht bleibt reine Darstellung über dem Grundriss, die jederzeit weichen kann.

Gegen Kachelwiederholung ist der belegte Weg nicht „mehr Kacheln", sondern **Auswahl je Feld**: pro Position eine von mehreren Varianten, deterministisch aus dem Seed. Inigo Quilez beschreibt genau das für Texturen — jedem Wiederholungsfeld einen pseudozufälligen Versatz geben —, und der TileGenerator sampelt Gelände aus einem großen Blatt statt aus einer Kachel. Wir wählen je Feld eine Variante und legen zwei weiche Fleckschichten darüber; Rechtecke über dem Raster ergäben auf weiter Sicht wieder ein Muster.

Die SoS-Kartengenerierung arbeitet mit einem 3 × 3-Ausschnitt der Weltkarte als Vorlage und zielt auf wiedererkennbare Landmarken (Devlog „Technology, Awe, and Localization"). Das bestätigt unsere Regel, dass Region und Weltkarte dieselbe Welt zeigen und die Karte aus Seed und Befehlsstrom reproduzierbar bleibt.

## Was wir übernehmen

| SoS | where-we-are |
|---|---|
| Raum statt Möbel | Gebäude sind Räume mit Boden, Wänden, Eingang, Einrichtung |
| Zugangsfelder | jedes Arbeitsmöbel nennt die Felder, auf denen gearbeitet wird |
| Vier Raumregeln | Prüfung im Kern, Meldung in der Ansicht |
| Effizienz je Raum | ein Wert je Raum, sichtbar im Panel, nicht neu erfunden |
| Baufläche im weiten Blick | neun Sichtstufen bis 20 %: die ganze Region, Bauraster als Umschalter |
| Dächer als Baukörper | im weiten Blick gedeckt, nah der Innenraum |
| Material je Raum | Wohnung Stroh, Werkstatt Ziegel mit Schornstein, Lager Schindel mit Ladeluke — je eigene Form |
| Geländevarianten | mehrere Zeichnungen je Fläche, Wahl je Feld aus dem Seed statt Zufall zur Laufzeit |
| Regionen mit Grenzen | persistente Weltkarte, ein Datensatz je Region |
| Karren und Wetter sichtbar | Ereignisse der Weltkarte laufen als Bewegung über die Karte |

## Was wir nicht übernehmen

- Keine zweite Wahrheit in der Ansicht: Räume, Effizienz und Bestände kommen aus
  dem Kern, die Ansicht liest sie nur.
- Keine SoS-Zahlen. Rezepte, Pools und Takte bleiben in `content/`.
- Keine feste Zoomstufe. Die weite Sicht ist Pflicht, weil Bauen Platz braucht.

## Offene Punkte

| ID | Frage | Status |
|---|---|---|
| V-31 | Wie viele Felder darf ein Raum je Zoomstufe zeigen, ohne unlesbar zu werden? | VORGESCHLAGEN |
| V-32 | Wird die Weltkarte je Region als eigener Datensatz geführt oder als ein Feld? | VORGESCHLAGEN |
| V-33 | Zieht die Kamera weiter den Bürgern nach oder bleibt sie auf der Baufläche? | VORGESCHLAGEN |
