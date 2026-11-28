# where we are

Pre-0.1. Kein spielbarer Build. Die technische Grundlage, auf der einer gebaut werden kann, ohne die Regeln zu raten.

Das Ziel sind Android und Browser, gleichberechtigt. Desktop bleibt Entwicklungs- und Zusatzplattform. Eine gemeinsame Java-Simulation wird über libGDX auf allen drei Zielen ausgegeben. Lokale Spielstände funktionieren ohne Konto und Netzwerk; Cloud-Synchronisierung ist optional.

Der Mensch, der später auf **Neues Leben** drückt, soll eine Siedlung vorfinden, die schon Ursachen hat: 48 Leute, Holz am Boden, eine Axt, die man aus dem bauen kann, was herumliegt, und einen Pflug, den niemand herbeiwünscht. Den gibt es erst, wenn die Felder lange genug bearbeitet wurden und ein Schmied ihn wirklich macht.

## Was diese Fassung festnagelt

- ein Takt, eine Phasenliste, ein Owner je Zustand
- Identität, die nicht davon abhängt, wohin die Kamera zeigt
- Kohorten, die zählen, statt 50.000 fast leere Schubladen zu öffnen
- Wissen als Siedlungspool ohne persönliche Obergrenze, Herstellung als physischer Vorgang
- Körper, die sich über Generationen verschieben, ohne dass ein Baum auf dem Bildschirm liegt
- Zufall und Hash, die ein Replay überleben
- ein gemeinsamer Java-Core für Android, Browser und Desktop
- plattformneutrale Saves; lokale Speicherung zuerst, Cloud optional

## Plattformvertrag

Siehe [Plattformarchitektur](docs/07-engine/platform-architecture.md) und [Engine](docs/07-engine/native-engine.md). Der Browser-Build nutzt libGDX HTML5/GWT. Deshalb muss der gemeinsame Java-Code innerhalb des unterstützten GWT-Sprach- und API-Subsets bleiben. JDK 21 ist die Build-/Desktop-Toolchain, nicht die Garantie, dass jede Java-21-Funktion im Browser verfügbar ist.

## Prüfung

`scripts/preflight.ps1` delegiert an `scripts/preflight.py`. Zweimal hintereinander auf einem sauberen Baum ist das Minimum. Der zweite Lauf darf sich nicht selbst als Baustelle melden.

## Was noch nicht existiert

Es gibt noch keinen Maven-/Gradle-Build, keine Simulation und keine Plattform-Launcher. Android- und Browser-Unterstützung sind jetzt Architekturentscheidungen, aber noch keine gemessenen Builds oder bestätigten Performancewerte.
