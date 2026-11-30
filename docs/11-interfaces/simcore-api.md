# Simcore-API und Views

`simcore.h` ist die C-Schnittstelle des Kerns, `simcore_views.h` beschreibt die
Read-Views. Eine View ist eine Lesart des Zustands, kein zweiter Speicher. Die
Fachregeln stehen in den verlinkten Dokumenten; hier steht der Vertrag der
Funktionen und Felder.

## Lebenszyklus

- `simcore_create` legt eine leere Welt an, `simcore_init` setzt Seed, Takt,
  Tageslänge und Vorratskonfiguration. `ticks_per_day > 0` ist Pflicht; ohne
  Bedürfnis-Konfiguration entstehen keine Bürger.
- `simcore_dispatch` ist der einzige Mutationspfad für Commands. `simcore_tick`
  ist nur der TICK-Command mit Zähler. Ein Tick erhöht die Uhr, führt die
  Tickregeln aus und löst an der Tagesgrenze genau einmal die Tagesregel aus.
- `simcore_save`/`simcore_load` prüfen Größe und Version vollständig vor dem
  Zustandswechsel; `simcore_get_hash` liest dieselbe kanonische Bytefolge.
  Unbekannte Versionen, beschädigte Blöcke und fehlende Pflichtfelder sind
  Fehler, keine stillen Nullen.
- Queries und Views ändern keinen Zustand und liefern keinen Zeiger auf
  veränderlichen Zustand, außer dem ausdrücklich dokumentierten Feldpuffer.

## View-Vertrag

- Views sind schreibgeschützt. Sie allokieren nicht, verändern keinen
  Weltzustand und halten keine zweite Wahrheit.
- `simcore_field_view_t.cells` zeigt auf den Feldpuffer der Welt und bleibt
  gültig, solange die Welt lebt. Die Anzeige kopiert nur, wenn sie den Puffer
  über das Weltleben hinaus braucht.
- Anzeigezustand wie die ausgewählte Person, NPC-Schalter und Zähler steht
  nicht im Save und nicht im Hash. Er darf den Tick nicht beeinflussen.
- `INV-006`: Eine View, die schreibt, ist keine View; sie ist ein Defekt.

## Welt und Regionen

- `simcore_region_view_t` liefert Id, Spalte/Zeile, Klima, Gelände, Holz,
  Stein, Erz, Nahrung, Bevölkerung, Garnison, Fraktion und Stättenzahl.
- `simcore_get_home_region` und `simcore_get_claim_count` lesen den Besitz aus
  dem Zustand. `simcore_claim_region` ist die einzige Besitzänderung.
- Karawanen-, Ereignis- und Geschichts-Views sind Lesarten aus Karte, Tick und
  Seed. Anzahl, Position und Fortschritt werden nicht als eigener Bestand
  gespeichert; die Vorgeschichte wird aus dem Seed abgeleitet.
- Die Karte hat feste Regionen. Ein Wechsel der Regionszahl braucht eine neue
  Generation und einen neuen Beleg.

## Personen und Vorrat

- `simcore_config_t` trägt Ration je Person, Anstieg je Tag und die Schwellen
  `eat_threshold`/`rest_threshold` im Bereich 0..1000.
- `simcore_citizen_view_t` liefert Hunger, Erholung, Handlung, Restticks,
  Arbeitsfortschritt, Zyklen, Arbeitsplatz, Rezept und die drei Milli-Werte
  für Stärke, Ausdauer und Ermüdung. Der Kern entscheidet die Handlung; die
  Anzeige liest sie nur.
- `simcore_provisions_view_t` ist die Vorratslage als Lesart: Stufe 0..4,
  fehlende und gezahlte Ration, hungrige und kritische Personen, Bürger, Tote
  und Ankünfte. Es gibt keinen zweiten Vorratsspeicher.
- `simcore_plan_recruit` und `simcore_recruit` prüfen dieselbe Aufnahmeregel:
  mögliche Personen und Ration je Person. Der Kern entscheidet über die
  Aufnahme, nicht die Anzeige.

## Arbeit, Rezepte, Wissen

- `simcore_assign_workplace` bindet eine Person an eine Sammelstätte; jeder
  abgeschlossene Zyklus trägt eine Ladung ins eine Lager. `0` hebt die Bindung
  auf. `simcore_assign_recipe` bindet ein Rezept; Ort, Werkzeug und Material
  werden im Kern geprüft.
- Rezepte, Zusatzmaterial, Ressourcen-Physik und Entdeckungskandidaten sind
  Inhalt aus `content/`, nicht Weltzustand. Der Host meldet sie an und meldet
  sie nach dem Laden erneut an. Sie stehen nicht im Save.
- `simcore_recipe_view_t` liefert Domäne, Können, Fähigkeit, Freischaltung und
  Voraussetzung. `simcore_knowledge_view_t` liefert Pools, Können, Kandidaten,
  erkannte Verfahren, Ereignisse und die letzte Kennung.
- `simcore_resource_phys_t` liefert Masse, Volumen und die abgeleitete Dichte
  in Milli-Einheiten. Die Werte kommen aus `content/resources.json` und werden
  nicht gespeichert.

## Bedrohung, Frieden, Status

- `simcore_pressure_view_t` liest Expansions- und Stagnationsdruck aus
  Regionen, Bürgern, Tag und Lager. Beide Drücke sind Lesart, kein zweiter
  Speicher.
- `simcore_threat_view_t` beschreibt den Zug einer Fremdmacht: aktiv, Zustand,
  Welle, Fraktion, Region, Start, Ziel, Entfernung, Reisetag, Ankunftstag,
  Stärke, Wachen, Verluste, Preis, gezahlten Tribut und Wellenabstand.
  Position und Ankunft folgen aus Karte und Tag; gesetzt ist nur die Zahl der
  Wachen.
- `simcore_set_watch` bindet Bürger als Wachen; mehr als die Siedlung trägt,
  wird abgewiesen. `simcore_make_peace` kauft den laufenden Zug gegen Tribut
  frei und lehnt ohne Zug oder Vorrat ab.
- `simcore_status_view_t` meldet `PLAYING` oder `CONQUERED`, die Besatzungsmacht
  und `game_over`. `game_over` ist nur wahr, wenn kein Bewohner mehr lebt;
  Eroberung beendet die Sandbox nicht.

## Anzeige und Host-Politik

- `simcore_select_citizen` setzt genau eine Person für die Anzeige; `0` hebt
  auf. Die Auswahl ist Anzeigezustand, nicht im Save und nicht im Hash.
- `simcore_set_npc_autonomy` und `simcore_set_npc_tendency` gehören dem Host.
  Die daraus gewählten Arbeitsplätze stehen im Save; Entscheidungs-, Wechsel-
  und Leerlaufzähler sind Auswertung.
- Rezepte, Ressourcen-Physik und Entdeckungen werden vom Host aus `content/`
  angemeldet. Nach dem Laden muss der Host sie erneut anmelden; der Kern
  speichert nur die Wirkung, nicht den Katalog.

## Siedlung und Bau

- `simcore_room_view_t` liefert Id, Typ, Spalte/Zeile, Breite und Höhe.
  `simcore_room_type_view_t` liefert Maße und Kosten je Typ; die Preise stehen
  im Kern, nicht in der Anzeige.
- `simcore_get_site_at` prüft den Footprint; `simcore_plan_room` ist der
  Trockenlauf derselben Bauregel, die `simcore_build_room` durchsetzt.
- `simcore_get_site_span` liefert Breite und Höhe einer Stätte als Kern-View.
  Die Anzeige rät keine Sprite-Maße; die Werte folgen derselben Wahrheit wie
  `simcore_get_site_at` und `simcore_plan_room`.
- `simcore_field_view_t` liefert Breite, Höhe, Version, Siedlungsanker,
  Zellenzahl und den Feldpuffer. Der Digest ist SHA-256 über die Felder.
- `simcore_room_occupied` liefert `OK`, wenn das Feld belegt ist, und
  `ROOM_BLOCKED`, wenn es frei ist. Die Belegung folgt aus den Räumen.

## Auftrieb und Projektile

- Auftriebsobjekte tragen Id, Ressource, Position, Geschwindigkeit, Eintauchtiefe,
  Zustand und Lebenszeit. Sie sind nicht im Save; der nächste Puffer wird je
  Tick neu berechnet.
- Geschosse sind Weltzustand: Ausgang, Ziel, Position, Richtung, Steig- und
  Flugdauer, Bilanz und je Geschoss ein Satz. Sie werden ganzzahlig in
  Festkomma gerechnet und nach den Bürgern, vor der Tagesregel bewegt.
- Der Geschossblock ist optional: Er fehlt, solange nie geschossen wurde, und
  eine Welt ohne Schuss behält ihre alten Bytes und Hashes. Ein Save mit Block
  wird vor dem Laden größen- und versionsgeprüft.
