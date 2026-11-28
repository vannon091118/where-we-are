# Wirtschaft, Sites und Logistik

Individuelle und aggregierte Bewohner verwenden dieselben Rezepte, Sites, Lots, Werkzeuge, Skill-Domains und Transportregeln. Aggregation reduziert die Auflösung der Arbeit, nicht die Regeln der Produktion.

## Sites und Baukosten

Worldgen erzeugt natürliche Sites: Bäume, Stein-/Feuersteinvorkommen, Büsche sowie Erz- und Kohlevorkommen. Bebaubare Sites haben in content/sites.json explizite Baukosten und Footprint. PlaceSite/BuildSite reserviert und verbraucht lokale Kosten atomar; ohne vollständige Kosten und freie Zellen wird abgelehnt. Die Site-Definition ist die Kostenquelle; das zugehörige Bau-Rezept darf Kosten nicht ein zweites Mal abbuchen.

## Bootstrap bis Eisen

1. Äste, Stein und Feuerstein werden an natürlichen Sites gesammelt.
2. Steinaxt, Spitzhacke, Hacke und Steinamboss werden auf clear_ground hergestellt.
3. Die Axt fällt Bäume; Rohholz wird zu Holzkohle verarbeitet.
4. Erz und Kohle kommen aus natürlich generierten Vorkommen; Mining verlangt Spitzhacke.
5. Eine Schmiede wird aus 20 Stein und 8 Rohholz auf clear_ground gebaut.
6. Eisenbarren benötigen 2 Erz, 1 Holzkohle, Schmiede, Steinamboss und Smithing 20.
7. Der Pflug wird nach Erkenntnis aus Holz, Eisen und Holzkohle gefertigt; plow_field verwendet ihn anschließend als Werkzeug.

Startwelt enthält Feld, freie Fläche und natürliche Vorkommen. Forge startet nicht gratis.

## Nahrung und Fasern

content/needs.json definiert Bedarfe, Altersäquivalente, Substitution, Schuldaufbau und Aggregatverbrauch. Beeren und Getreide sind Nahrungsalternativen. Fasern werden über weave_cloth zu Tuch; Tuch wird durch langsamen Kleidungsbedarf verbraucht. Fehlende Nahrung erzeugt Hungerlast, keine Ersatzwaren.

## Praxis und Rollen

Jedes Rezept deklariert practiceDomain. Diese Domain ist maßgeblich; Berufsband ist nur Fallback für Tätigkeiten ohne Rezept. Beerenpflücken ist FORAGING, Feldarbeit FARMING, Eisenverarbeitung SMITHING, Rad-/Zahnradbau MECHANICS. MECHANIC und ENGINEER werden aus Traits, tatsächlichen Skills und Entdeckungen abgeleitet.

## Geld

Startgeld: 200 Mark in der Siedlungskasse plus 18 Haushalte × 10 Mark = 180 Mark. Lohn, Steuer, Gebühr und Diebstahl sind Umbuchungen, keine Geldquellen. Kontensumme muss jederzeit der Summe der Münz-Lots entsprechen. Nur explizite Mint-/Vernichtungsereignisse ändern Gesamtmenge; aktuell gibt es keine solche Quelle.
