# Zustandsmaschinen

Eine Liste. Abweichende Schreibweisen in anderen Dateien sind falsch.

## PersonModus

`AGGREGATED` ↔ `INDIVIDUAL`. Ereignisse: `PersonIndividualized`, `PersonAggregated`. Kein dritter Zustand.


## Arbeit

`UNASSIGNED` → `AVAILABLE` → `ASSIGNED` → `RUNNING` → `COMPLETED` oder `BLOCKED`. Blockgründe: Kapazität, Skill, Site, Werkzeug, Material oder Prioritätsentzug. Arbeitsband ist kein Praxis-Domain.

## Bau

`REQUESTED` → `COSTS_RESERVED` → `SITE_PLACED` oder `BLOCKED`. Abbruch vor Site-Platzierung gibt reservierte Lots zurück. Kosten werden nur einmal verbraucht.

## Lot

`AVAILABLE` → `RESERVED` → `IN_TRANSIT` → (`AVAILABLE` am Ziel über Event `TransportDelivered` | `LOST` | `PLUNDERED` | `DAMAGED`). `AVAILABLE` → `CONSUMED`. `DAMAGED` verhält sich wie `AVAILABLE` mit Qualitätsfeld.

## Transport

`NEED` → `PLANNED` → `ASSIGNED` → `TRAVELING` → Event `TransportDelivered` oder Zustand `FAILED`.

## Produktion

`QUEUED` → `RUNNING` → `DONE` oder `BLOCKED`. `BLOCKED` ist kein stiller Erfolg. Grund im Payload: Material, Werkzeug, Skill, Ort, Erkenntnis.

## Erkenntnis

Siehe Pipeline im Wissensvertrag. `FAILED` ist ein echter Zustand.

## Recht

`STATUTE_PROPOSED` → `STATUTE_ACTIVE` oder `STATUTE_REJECTED`. `CASE_OPEN` → `CASE_RULED`. Ohne besetztes Gericht ist der Spieler der Richter und sieht `CASE_OPEN` in der Fallliste. Mit Gericht urteilt das Gericht nach `STATUTE_ACTIVE`. Tradition zum Start ist ein Satz aktiver Gesetze, kein paralleles System.
