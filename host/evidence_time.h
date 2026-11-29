#ifndef HOST_EVIDENCE_TIME_H_INCLUDED
#define HOST_EVIDENCE_TIME_H_INCLUDED

/* Fester Beleg-Takt der statischen Host-Modi (--assets, --map, --world,
   --hud). Jeder Lauf zeichnet mit derselben Zeit, damit Wasserframes, Gras im
   Wind sowie Staetten- und Figurenframes festliegen und die PNGs
   byte-reproduzierbar sind. Der Wert ist kein Simulationszustand: er geht
   weder in den Kern noch in den Hash ein, sondern nur in die Anzeige.

   --world-live nutzt bewusst weiter (float)GetTime(): die interaktive Ansicht
   ist keine Bildquelle fuer Belege und soll sich nicht "fixieren" lassen.
   Wer ein Belegbild braucht, nimmt --world, --hud, --assets oder --map. */
#define HOST_EVIDENCE_SECONDS 0.55f

/* Zweite feste Phase, nur fuer den Animationsvergleich in --assets: der
   Streifen zeigt zwei verschiedene, jeweils feste Zeitpunkte. */
#define HOST_EVIDENCE_ANIM_SECONDS 1.03f

#endif /* HOST_EVIDENCE_TIME_H_INCLUDED */
