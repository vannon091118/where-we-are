# Event- und Command-Katalog

Pflichtfelder jeder Nachricht: `id`, `tick`, `phase`, `sender`, `kind` (`COMMAND`, `EVENT` oder `QUERY`), `targetOwner` bei Commands, `entityIds`, `causedBy`, `schemaVersion`.

Queries haben dieselben Felder außer `targetOwner` und schreiben nicht.

| Name | Art | Owner | Wirkung |
|---|---|---|---|
| `SelectPerson` | COMMAND | Population | klappt diese Id auf, wenn aggregiert |
| `SelectCohortMember` | COMMAND | Population | kleinste Id im Schlüssel, klappt sie auf |
| `SetWorkPriority` | COMMAND | Labor | Priorität einer Bandbreite |
| `PlaceSite` | COMMAND | World | Stätte setzen, wenn die Zellen frei sind |
| `RequestTransport` | COMMAND | Logistics | Transport anlegen |
| `RequestProduction` | COMMAND | Production | Auftrag, sofern das Rezept darf |
| `BuildSite` | COMMAND | World | Site anhand content/sites.json mit Kosten und Footprint errichten |
| `BuildRoom` | COMMAND | World | Raum aus content/rooms.json auf das Bauraster setzen, Kosten buchen, Felder belegen |
| `AssignWorkplace` | COMMAND | World | Person an eine Sammelstätte binden; jeder Zyklus trägt eine Ladung ins Lager, `0` hebt die Bindung auf |
| `SelectPerson` | COMMAND | Population | Person für die Anzeige wählen; reiner Anzeigezustand, nicht gespeichert und nicht gehasht, `0` hebt auf |
| `AssignRecipe` | COMMAND | World | Person an ein Rezept binden; Stätte plus Werkzeug erzeugt das Ergebnis statt der Rohstoffladung, `0` nimmt das Rezept weg |
| `RecordPractice` | COMMAND | Knowledge | Praxis aus activityId, domain und units buchen |
| `SubmitProductionOutputs` | COMMAND | Logistics | Output-Lots nach erfolgreichem Production-Commit übernehmen |
| `PayWage` | COMMAND | Economy | Buchung und Münzbewegung |
| `DeclareWar` | COMMAND | Security | bitte um Krieg, noch kein Krieg |
| `ProposeExperiment` | COMMAND | Knowledge | Experiment prüfen |
| `EnactStatute` | COMMAND | Law | Gesetz aktivieren |
| `PersonBorn` | EVENT | Population | Id vergeben |
| `PersonDied` | EVENT | Population | zählt nicht mehr |
| `PersonIndividualized` | EVENT | Population | Modus gewechselt, Zähler minus eins |
| `PersonAggregated` | EVENT | Population | Zähler plus eins |
| `WorkOrderCreated` | EVENT | Labor | Auftrag existiert |
| `WorkOrderStarted` | EVENT | Labor | ausführbare Kapazität zugewiesen |
| `WorkOrderBlocked` | EVENT | Labor | Voraussetzungen fehlen |
| `InventoryReserved` | EVENT | Logistics | Lot reserviert |
| `TransportDelivered` | EVENT | Logistics | Lot am Ziel verfügbar |
| `TransportFailed` | EVENT | Logistics | siehe Lot-Zustand im Payload |
| `LotLost` | EVENT | Logistics | terminal |
| `LotPlundered` | EVENT | Logistics | neues Lot beim Nehmer |
| `LotDamaged` | EVENT | Logistics | Qualität runter |
| `SitePlaced` | EVENT | World | Site mit bezahlten Kosten und Footprint erstellt |
| `ProductionCompleted` | EVENT | Production | Output-Lot erzeugt |
| `ProductionBlocked` | EVENT | Production | Grund im Payload |
| `PracticeAdded` | EVENT | Knowledge | Pool um den Betrag erhöht |
| `ExperimentFailed` | EVENT | Knowledge | Zustand FAILED |
| `DiscoveryRecorded` | EVENT | Knowledge | Erkenntnis da, kein Gegenstand |
| `WagePaid` | EVENT | Economy | Konten ausgeglichen |
| `WarDeclared` | EVENT | Security | Krieg ist Tatsache |
| `BattleStarted` | EVENT | Security | Front existiert |
| `ThreatDetected` | EVENT | Security | Bedrohung mit Ort |
| `PetitionSubmitted` | EVENT | Society | Forderung |
| `TrustChanged` | EVENT | Relations | Kante neu |
| `GetLocalLots` | QUERY | Logistics | Lots an einem Ort |
| `GetAccountBalance` | QUERY | Economy | Summe, die zu den Lots passen muss |
| `GetDiscoveryState` | QUERY | Knowledge | Stand einer Erkenntnis |
| `GetCohortCount` | QUERY | Population | Zähler, keine Ids |
| `GetPerson` | QUERY | Population | voll, nur wenn individuell, sonst kompakt |

`InstitutionEstablished` gibt es nicht als namenloses Ereignis. Eine Institution ist eine Stätte plus Personal und entsteht über `PlaceSite` und Arbeitsaufträge.

Beobachtung ohne Command kommt im Katalog nicht vor. Absicht.


## Tatsächlich implementierter Host-Subset

Der Gate-0-C11-Host exponiert aktuell die folgenden synchronen Mutationen:

| C/Lua-Command | Parameter | Wirkung |
|---|---|---|
| CreateSite | siteId, siteTypeId, x, y | Site-Instanz mit stabiler ID anlegen |
| AddLot | siteId, resourceId, amount | Menge lokal an einer Site hinzufügen (nur Initialisierung/Testadapter) |
| TransferLot | sourceSiteId, destinationSiteId, resourceId, amount | Menge atomar zwischen zwei Sites verschieben |
| ConsumeLot | siteId, resourceId, amount | Menge lokal verbrauchen |
| Tick | count | deterministischen Tick-Zähler fortschreiben |

Queries: GetSiteResource liest einen lokalen Bestand; GetResource summiert alle Sites als Read-Model; GetSiteCount liefert die Anzahl der Site-Instanzen. Resource- und Site-Type-IDs kommen aus numericId in den Content-JSON-Dateien.

Wichtig: Dieser Host-Subset mutiert synchron. Er stellt noch keine kanonische INTAKE-Queue, Command-Log-Idempotenz oder Event-Emission dar. Die Namen und Verträge oben sind die Zielarchitektur; der Host ist derzeit ein technischer Adapter, nicht die fertige Owner-/Event-Pipeline.
