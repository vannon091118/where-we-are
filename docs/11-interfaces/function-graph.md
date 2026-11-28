# Funktionsgraph

```mermaid
flowchart LR
  RES[Ressourcenlage] --> LOG[Logistik]
  LOG --> PROD[Produktion]
  PROD --> LOG
  PROD --> KNOW[Wissen]
  KNOW --> PROD
  LOG --> ECO[Handel und Konten]
  POP[Bevölkerung] --> JOB[Arbeit]
  JOB --> PROD
  JOB --> LOG
  WORLD[Welt] --> RES
```

Regeln:

- Logistics nach Production ist die Materialkante. Ohne sie ist der Graph falsch.
- Production nach Logistics ist das neue Lot.
- Knowledge gibt keine Güter aus. Es gibt nur frei, welches Rezept Production überhaupt annehmen darf.
- Presentation hängt nicht in diesem Graphen. Sie liest Snapshots nach COMMIT.
