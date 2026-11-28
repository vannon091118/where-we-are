# Bildsprache

Reduziert, lesbar, wenige Farben. Figuren haben eine klare Silhouette. Die Palette `base` ist die einzige Quelle für Farbwerte. Zeichnungen nennen Indizes, keine Hex-Zahlen.

Zielgröße einer Person: 16 auf 24 Pixel, Fußpunkt im Anker der Zeichnung. Animation ist eine Folge von Frames mit Dauer. Kein externes Grafikpaket, keine Lizenz an einer PNG, die ein Agent nicht diffen kann.

Die Engine skaliert ganzzahlig. Sie filtert nicht weich. UI-Text ist kein Pixel-Sprite; UI-Text kommt aus der String-Matrix.
