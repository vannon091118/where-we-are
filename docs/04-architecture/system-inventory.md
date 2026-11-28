# Systeminventar

OWNER-KANON

| Owner | Wahrheit |
|---|---|
| Kernel | Takt, Command-Warteschlange, Owner-Reihenfolge in INTAKE |
| World | Karte, Klima, Kalender, Zellen, Verderb der Welt |
| Population | PersonId, Haushalte, Modi, Kohorten, Bedürfnisse, Traits |
| Labor | Arbeitsaufträge und Schichtwahl |
| Logistics | Lots, Transporte, Lagerort |
| Production | Rezeptausführung, Output-Lots an Logistics übergeben via Command |
| Economy | Konten, Münzen, Preise, Löhne, Steuern |
| Knowledge | Praxispools, Experimente, Entdeckungen |
| Society | Gruppen, Forderungen, Kultur |
| Law | Gesetze und Fälle |
| Relations | Vertrauenskanten |
| Security | Bedrohungen, Verbände, Kämpfe |
| Persistence | Snapshots, Log, Zustandshash |
| Presentation | liest nur Snapshots, schreibt keine Simulationswahrheit |
| Input | legt Spielercommands in die Warteschlange, schreibt keinen Weltzustand |

Build-Status aller Zeilen in Pre-0.1: spezifiziert, nicht gebaut. Das ist kein Entscheidungsstatus. Entscheidungsstatus stehen im Register.

`InstitutionState` gehört Law, wenn es ein Gericht oder eine Kanzlei ist, und Security, wenn es Wache oder Heer ist. Es gibt keinen Owner namens „jeweilig“.
