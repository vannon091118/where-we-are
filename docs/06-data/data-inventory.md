# Dateninventar

| Objekt | Owner | Persistenz |
|---|---|---|
| WorldState | World | Snapshot |
| RegionState | World | Snapshot |
| SettlementState | World | Snapshot |
| SiteState | World | Snapshot |
| CellPatch | World | Snapshot, nur geladene Siedlungen vollständig |
| PersonIdentity | Population | immer |
| PersonState | Population | nur INDIVIDUAL |
| CohortState | Population | immer, ohne Personenliste |
| Household | Population | Snapshot |
| SkillProfile | Labor | Snapshot |
| WorkOrder | Labor | bis Abschluss |
| ResourceLot | Logistics | bis CONSUMED oder LOST |
| TransportOrder | Logistics | bis Abschluss |
| Account | Economy | Snapshot |
| PriceQuote | Economy | abgeleitet, nicht zweite Wahrheit; Cache wird verworfen |
| KnowledgePool | Knowledge | Snapshot |
| DiscoveryState | Knowledge | Snapshot |
| ExperimentRecord | Knowledge | Snapshot |
| GroupState | Society | Snapshot |
| TrustEdge | Relations | Snapshot |
| Statute | Law | Snapshot |
| CaseFile | Law | bis Urteil, dann Archiv |
| Force | Security | Snapshot |
| CommandRecord | Kernel | Log |
| EventRecord | auslösender Owner, gespeichert von Persistence | Log, später verdichtet |

Armeen sind `Force`. Fronten sind Orte plus `Force`. Fraktionen sind GroupState mit Art `FACTION`. Rezepte sind Inhalt aus `content/`, nicht Laufzeitzustand. Assets sind Dateien.

Verdichtung: EventRecords, die älter sind als zehn Simulationsjahre, werden je Jahr und Kohorte zu einer Summe, außer die Person lebt noch und ist individuell: die behält die letzten 256 Events, der Rest geht in die Jahressumme. Verdichtung verliert die Einzelzeile und behält die Ursache als Zähler, nicht als Stimmungstext.

Abgeleitete Summen werden neu gerechnet. Sie stehen nicht als konkurrierende Wahrheit im Save.


## Site-lokale Mengen im Gate-0-Host

content/site-instances.json enthält konkrete Site-Instanzen mit stabiler ID, Site-Typ, Koordinaten und optionalem Anfangsbestand. Der Anfangsbestand liegt am store_tent, nicht in einem global mutierbaren Vorrat.

Der aktuelle C11-Smoke-Test speichert Mengen pro Site und Ressource. Die globale Ressourcenabfrage ist nur eine neu berechnete Summe. TRANSFER_LOT verschiebt Mengen atomar zwischen Sites. Individuelle ResourceLot-IDs, Qualität, Verderb, Eigentum, Transportaufträge und NPC-Träger sind noch nicht implementiert.
