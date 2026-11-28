# Architektur

Vier Trennungen:

1. Simulation kennt keine Fenstergröße.
2. Jeder Zustand hat einen Owner.
3. Commands bitten, Events berichten, Queries lesen.
4. Darstellung rastert Zeichnungen und zeigt Strings. Sie führt keine Regeln ein.

Die Reihenfolge eines Ticks hat eine Datei: [simulation-kernel.md](simulation-kernel.md). Owner: [system-inventory.md](system-inventory.md).
