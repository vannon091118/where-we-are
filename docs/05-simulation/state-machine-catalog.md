# Zustandsmaschinen

Eine kanonische Liste. Commands lösen Übergänge aus; Events bestätigen Übergänge.

## PersonModus

AGGREGATED ↔ INDIVIDUAL. Events: PersonIndividualized, PersonAggregated. Kein dritter Zustand.

## Arbeit

UNASSIGNED → AVAILABLE → ASSIGNED → RUNNING → COMPLETED oder BLOCKED. Blockgründe: Kapazität, Skill, Site, Werkzeug, Material oder Prioritätsentzug. Arbeitsband ist kein Praxis-Domain.

## Bau

REQUESTED → COSTS_RESERVED → SITE_PLACED oder BLOCKED. Abbruch vor Site-Platzierung gibt reservierte Lots zurück. Kosten werden nur einmal verbraucht.

## Lot

AVAILABLE → RESERVED → IN_TRANSIT → AVAILABLE am Ziel oder LOST, PLUNDERED, DAMAGED. AVAILABLE → CONSUMED. DAMAGED bleibt mit Qualitätsfeld nutzbar.

## Transport

NEED → PLANNED → ASSIGNED → TRAVELING → TransportDelivered oder FAILED.

## Produktion

QUEUED → RUNNING → DONE oder BLOCKED. Gründe: Material, Werkzeug, Skill, Ort, Erkenntnis.

## Erkenntnis

ELIGIBLE → EXPERIMENTING → DISCOVERED oder FAILED; danach DIFFUSED/PRESERVED und MANUFACTURABLE erst bei erfüllten Rezept-/Site-/Skill-Voraussetzungen.

## Recht

STATUTE_PROPOSED → STATUTE_ACTIVE oder STATUTE_REJECTED. CASE_OPEN → CASE_RULED. Ohne Gericht urteilt der Spieler.
