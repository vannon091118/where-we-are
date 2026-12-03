#ifndef HOST_FIELD_CHECK_H_INCLUDED
#define HOST_FIELD_CHECK_H_INCLUDED

/* T2/D-81: Prueft Kamera und Projektion ohne Fenster: Umlauf ueber die Naht,
   Klemme am Pol, Ovalstauchung, Rueckrechnung des Klicks und den Referenzseed.
   Exit 0 nur, wenn jede Pruefung gruen ist. */
int host_run_field_check(void);

#endif /* HOST_FIELD_CHECK_H_INCLUDED */
