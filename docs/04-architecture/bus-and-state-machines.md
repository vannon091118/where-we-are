# Bus und Maschinen

Der Bus trägt Commands und Events mit den Pflichtfeldern aus dem Katalog. Er ist kein zweiter Speicher. Der Owner wendet die Maschine an, der Bus liefert nur.

Arbeit, Transport, Produktion und Bau besitzen getrennte Zustandsmaschinen aus state-machine-catalog.md, teilen aber dieselbe Validierungsreihenfolge: Owner, Freischaltung, Site, lokale Inputs, Werkzeug, Skill, Kapazität, Kosten, atomarer Commit. Keine Domäne darf Prüfungen umgehen oder eine zweite Wirtschaft führen.

Wiederholte Event-Ids sind No-Op. Commands sind über commandId idempotent; Output-Lots werden nur nach erfolgreichem Production-Commit an Logistics übergeben.
