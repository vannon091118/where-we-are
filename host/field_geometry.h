#ifndef HOST_FIELD_GEOMETRY_H_INCLUDED
#define HOST_FIELD_GEOMETRY_H_INCLUDED

#include "simcore.h"

/* D-81: Ein Feld ist 32 Weltpunkte; die Region ist 128x80 Felder. Diese Datei
   ist der eine Owner von FIELD_WORLD, der Weltgroesse und der Ovalprojektion.
   x laeuft um, y endet am Pol: die Anzeige klemmt dort, statt zu wickeln. */
#define FIELD_WORLD 32.0f
#define HOST_WORLD_WIDTH ((float)SIMCORE_REGION_FIELD_COLS * FIELD_WORLD)
#define HOST_WORLD_HEIGHT ((float)SIMCORE_REGION_FIELD_ROWS * FIELD_WORLD)
#define HOST_WORLD_CENTER_X (HOST_WORLD_WIDTH * 0.5f)

/* Unterhalb dieser Zoomstufe zeigt die Uebersicht den Planeten genau einmal
   statt ihn zu wiederholen; darueber laeuft die Karte ueber den Rand. */
#define HOST_MAP_WRAP_ZOOM 0.45f

/* Umlaufender Abstand zur naechsten Kopie, Bereich [-Breite/2, Breite/2). */
float host_field_wrap_delta(float delta);
/* Position auf die Karte legen: x in [0, Breite), y geklemmt. */
float host_field_wrap_x(float world_x);
float host_field_clamp_y(float world_y);
/* Ovalprojektion: horizontale Stauchung nach Breitengrad, 1 am Aequator und
   gegen 0 am Pol. Die Erde liegt damit wie aufgeschnitten und ausgerollt. */
float host_map_squeeze(float world_y);
/* Feldindex unter einem Weltpunkt. */
int32_t host_field_col_at(float world_x);
int32_t host_field_row_at(float world_y);

#endif /* HOST_FIELD_GEOMETRY_H_INCLUDED */
