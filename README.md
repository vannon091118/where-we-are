# where we are

Pre-0.1. Kein spielbarer Build. Die technische Grundlage, auf der einer gebaut werden kann, ohne die Regeln zu raten.

Der Mensch, der später auf **Neues Leben** drückt, soll eine Siedlung vorfinden, die schon Ursachen hat: 48 Leute, Holz am Boden, eine Axt, die man aus dem bauen kann, was herumliegt, und einen Pflug, den niemand herbeiwünscht. Den gibt es erst, wenn die Felder lange genug bearbeitet wurden und ein Schmied ihn wirklich macht.

## Was diese Fassung festnagelt

- ein Takt, eine Phasenliste, ein Owner je Zustand
- Identität, die nicht davon abhängt, wohin die Kamera zeigt
- Kohorten, die zählen, statt 50.000 fast leere Schubladen zu öffnen
- Wissen als Siedlungspool ohne persönliche Obergrenze, Herstellung als physischer Vorgang
- Körper, die sich über Generationen verschieben, ohne dass ein Baum auf dem Bildschirm liegt
- Zufall und Hash, die ein Replay überleben

Die Zahlen liegen in [content/](content/kernel.json). Die Entscheidungen liegen in [docs/09-planning/decision-register.md](docs/09-planning/decision-register.md). Die Navigation liegt in [docs/INDEX.md](docs/INDEX.md).

## Prüfung

`scripts/preflight.ps1` delegiert an `scripts/preflight.py`. Zweimal hintereinander auf einem sauberen Baum ist das Minimum. Der zweite Lauf darf sich nicht selbst als Baustelle melden.

## Was noch nicht existiert

Fenster, Simulation, Tests gegen eine laufende JVM. Java 21 ist die festgelegte Zielplattform, kein hier gemessener Compilerlauf.
