# Visuelle Wahrheit

Die Wahrheit ist der Snapshot. Ein Bild ist ein Beleg, dass der Renderer ihn gezeigt hat, kein Beleg, dass die Wirtschaft stimmt.

Solange kein Fenster existiert, gibt es keinen Screenshot-Beleg. Die Beispielzeichnung wird strukturell geprüft: Maße, Palette, Zeichen. Das ist kein Bildbeweis für ein Spiel.

Wenn die Anwendung steht, kommen Screenshots aus dem echten Framebuffer des jeweiligen Zieles: Desktop, Android-Gerät und echter Browser. Browserbilder dürfen nicht aus einer separaten Web-Mock-Oberfläche stammen. Touch-Layouts, abgeschnittene UI, Pixeldichte, Zoom und Lesbarkeit werden auf realen Mobilgeräten geprüft.

Dieselbe Szene nach demselben Tick ist pixelgleich, soweit derselbe Renderer und dieselben Asset-Versionen verwendet werden. Plattformübergreifende Screenshot-Pixelgleichheit ist wegen unterschiedlicher GPU-/WebGL-Ausgabe kein Simulationsbeweis und wird nicht verlangt. Der Simulationshash ist der plattformübergreifende Wahrheitsbeleg.

Ein visueller Agent muss den tatsächlich laufenden Build bedienen und Screenshots/Frames aus dem Spiel erfassen. DOM-Tests oder eine statische Vorschau ersetzen diesen Beleg nicht.
