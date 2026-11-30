# Arbeit und Produktion

Der Spieler setzt Orte, Prioritäten und Aufträge. Personen nehmen Arbeit an, die sie können, erreichen und aushalten. Ein Arbeitsplatz ist kein Bann und ein Beruf erzeugt keine Ressource aus dem Nichts.

## Physischer Ablauf

Eine objektgebundene Tätigkeit läuft nur, wenn der Bewohner:

1. einen gültigen Auftrag und ein erreichbares Ziel hat;
2. den tatsächlichen Arbeitsplatz oder das benötigte Objekt über eine gültige Route erreicht;
3. die nötigen Inputs, Werkzeuge, Fähigkeiten und freien Interaktionsplätze vorfindet;
4. das Objekt sichtbar und über eine passende Handlung benutzt;
5. den Arbeitsfortschritt nach den Regeln des Kerns abschließt.

Die sichtbare Animation muss zu Objekt und Handlung passen: Holzfällen mit Werkzeug am Baum, Schmieden am Amboss, Ernten am Feld, Laden am Lager, Tragen mit tatsächlicher Ladung. Ein Bewohner darf nicht an einem anderen Ort arbeiten, während die Darstellung ihn nur dekorativ neben das Gebäude stellt.

## Voraussetzungen und Buchung

Ein Auftrag läuft nur, wenn das Rezept bekannt ist, Inputs am selben Ort AVAILABLE sind oder in diesem Tick gültig geliefert wurden, Werkzeug und Skill stimmen und der Platz frei ist. Sonst passiert nichts. Es wird nicht „trotzdem ein bisschen“ produziert.

Der tatsächliche Arbeitsabschluss erzeugt die zugehörige Buchung, Praxis und Events. Eine Animation erzeugt keine Ressourcen; ein Ressourcen-Output darf umgekehrt keine Tätigkeit vortäuschen, die nicht stattgefunden hat.

Autonome Experimente dürfen freie Zeit und ihr eigenes Material verbrauchen. Sie dürfen keine reservierten Güter und keine Ruhephase stehlen.

## Lesbarkeit

- Der Bewohner, das Objekt und die Tätigkeit müssen als zusammengehörige Handlung erkennbar sein.
- Ein Werkzeug ist am Arbeitsplatz oder beim Bewohner sichtbar, solange es benutzt oder getragen wird.
- Fehlen Material, Werkzeug, Skill, Zugang oder freie Kapazität, bleibt die Tätigkeit blockiert und der Grund wird am Ort verständlich.
- Ein Wechsel der Kamera oder der LOD-Stufe darf die Tätigkeit nicht abbrechen oder abschließen.
- Außerhalb des sichtbaren Ausschnitts gelten dieselben Regeln; beim Zurückkehren werden dieselben Positionen, Zustände und Fortschritte dargestellt.

Die Bildsprache steht im [visuellen Stil- und Lesbarkeitsvertrag](../01-vision/visual-style-contract.md). Die Ressourcen- und Transportregeln stehen im [Wirtschafts- und Logistikvertrag](economy-logistics-contract.md).
