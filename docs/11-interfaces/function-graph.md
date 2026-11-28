# Funktionsgraph

```mermaid
flowchart LR
  WORLD[Worldgen und Sites] --> RES[Ressourcenlots]
  NEEDS[Bedürfnisse] --> LAB[Arbeit]
  POP[Population / Kohorten] --> LAB
  LAB --> PROD[Produktion]
  RES --> LOG[Logistik]
  LOG --> PROD
  PROD --> LOG
  PROD --> KNOW[Praxis / Wissen]
  KNOW --> PROD
  SITES[Sites / Baukosten] --> PROD
  LOG --> ECO[Handel und Konten]
  SOC[Society / Gruppen] --> LAB
```

Logistics liefert Inputs an lokale Produktion; Production liefert Output-Lots zurück. Bedürfnisse erzeugen Nachfrage, keine Güter. Knowledge schaltet Rezepte frei und erhält Praxis aus tatsächlicher Tätigkeit. Sites und Werkzeuge sind harte Voraussetzungen. Individuelle und aggregierte Produktion nutzen denselben Graphen.
