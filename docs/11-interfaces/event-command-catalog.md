# Event- und Command-Katalog

Pflichtfelder jeder Nachricht: id, tick, phase, sender, kind (COMMAND, EVENT oder QUERY), targetOwner bei Commands, entityIds, causedBy, schemaVersion.

| Name | Art | Owner | Wirkung |
|---|---|---|---|
| SelectPerson | COMMAND | Population | individualisiert eine vorhandene PersonId |
| SelectCohortMember | COMMAND | Population | wählt deterministisch eine existierende aggregierte Identität |
| SetWorkPriority | COMMAND | Labor | Priorität einer Bandbreite setzen |
| PlaceSite | COMMAND | World | Site nur mit definierten Kosten und freiem Footprint setzen |
| BuildSite | COMMAND | World | Bau-Rezept ausführen und Site-Kosten atomar abbuchen |
| RequestTransport | COMMAND | Logistics | Transport anlegen |
| RequestProduction | COMMAND | Production | Auftrag nach Rezept-/Site-/Werkzeug-/Skill-/Lot-Prüfung anlegen |
| RecordPractice | COMMAND | Knowledge | Praxis aus activityId, domain und units buchen |
| SubmitProductionOutputs | COMMAND | Logistics | Output-Lots nach erfolgreichem Production-Commit übernehmen |
| PayWage | COMMAND | Economy | Konten umbuchen, Münz-Lots bewegen |
| DeclareWar | COMMAND | Security | Kriegsantrag stellen |
| ProposeExperiment | COMMAND | Knowledge | Experiment prüfen |
| EnactStatute | COMMAND | Law | Gesetz aktivieren |
| PersonIndividualized | EVENT | Population | Modus gewechselt, Zähler atomar angepasst |
| PersonAggregated | EVENT | Population | Modus gewechselt, Zähler atomar angepasst |
| WorkOrderCreated | EVENT | Labor | Arbeitsauftrag existiert |
| WorkOrderStarted | EVENT | Labor | ausführbare Kapazität zugewiesen |
| WorkOrderBlocked | EVENT | Labor | Voraussetzungen fehlen |
| SitePlaced | EVENT | World | Site mit bezahlten Kosten und Footprint erstellt |
| TransportDelivered | EVENT | Logistics | Lot am Ziel AVAILABLE |
| ProductionCompleted | EVENT | Production | Output-Lot erzeugt |
| ProductionBlocked | EVENT | Production | Blockgrund im Payload |
| PracticeAdded | EVENT | Knowledge | Pool steigt aus tatsächlicher activityDomain |
| ExperimentFailed | EVENT | Knowledge | Zustand FAILED |
| DiscoveryRecorded | EVENT | Knowledge | Erkenntnis vorhanden, kein Gegenstand |
| WagePaid | EVENT | Economy | Konten ausgeglichen; Geldmenge unverändert |
| GetLocalLots | QUERY | Logistics | lokale Lots lesen |
| GetAccountBalance | QUERY | Economy | Kontensumme lesen |
| GetDiscoveryState | QUERY | Knowledge | Erkenntniszustand lesen |
| GetCohortCount | QUERY | Population | Kohortenzähler lesen |
| GetPerson | QUERY | Population | individueller oder kompakter Datensatz lesen |

Alle Commands und Events müssen causedBy/causation tragen. Commands sind idempotent über commandId; Events über eventId. Kein namenloser Command ist zulässig.
