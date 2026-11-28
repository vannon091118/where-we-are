# Identität, Kohorte und Ausführung

Jede lebende Person besitzt genau eine stabile PersonId. Individualisierung ändert nur den Simulationsmodus, niemals die ID oder den Identitätszähler. Kompakte Identitätsrecords bleiben persistierte Records und werden im Speicherbudget mitgerechnet; sie sind keine versteckte Vollsimulation.

## Kohortenschlüssel

Kanonischer Schlüssel: settlementId, lifeStage, occupationBand. Region wird über die Siedlung aufgelöst. Wohlstand, Gesundheit, Kultur, Skill und Bedürfnislast sind Verteilungen innerhalb der Kohorte. Bei 16 Regionen × 8 Siedlungen × 3 Lebensphasen × 8 Berufsgruppen liegt die theoretische Obergrenze bei 3072 Kohorten.

## Aggregierte Ausführung derselben Physik

Kohorten sind keine Staffage und besitzen keine zweite Wirtschaft. Sie führen dieselben Recipe- und Site-Verträge in deterministischen ganzzahligen Batches aus. Arbeitskapazität und Skill-Verteilungen bestimmen ausführbare Arbeitseinheiten. Site-Zustand, lokale Lots, Werkzeugverfügbarkeit, Rezeptfreischaltung und Bauzustand gelten identisch zur individuellen Produktion. Input-Lots werden lokal reserviert und verbraucht; Output-Lots entstehen nach denselben Erhaltungsregeln und gehen an Logistics. Kein aggregiertes Rezept darf Güter erzeugen, die das individuelle Rezept nicht erzeugen dürfte. Praxis wird nach tatsächlicher Tätigkeit und Domain gebucht, nicht nach occupationBand.

Der Aggregatresolver erfindet keine PersonId und wählt keine Person aus einer versteckten Liste. Konkrete Menschen werden nur durch SelectCohortMember individualisiert. Kamera und bloße Sichtbarkeit sind niemals Auslöser.

## Speicher und Hash

Identitätsrecords bleiben persistiert. COMMIT hasht nicht jedes Record neu, sondern nur dirty canonical sections. Vollständige Reconciliation erfolgt bei Snapshot, Save und Replay-Ende. Speicherbudgets zählen Identitätsrecords, Lots, Cohorts und Event-Log getrennt.
