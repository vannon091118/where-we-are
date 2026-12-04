/* Chronik im Host: die juengsten Eintraege kommen aus simcore_get_history.
   Kein zweiter Zaehler, keine Ableitung; was der Kern nicht hat, zeigt der
   Host nicht. Das Panel und der JSON-Beleg lesen dieselben Kernzeilen. */
#ifndef HOST_HISTORY_PANEL_H
#define HOST_HISTORY_PANEL_H

#include "raylib.h"
#include "simcore.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>

#define HOST_HISTORY_ROWS 6u
#define HOST_HISTORY_TEXT 96u

/* Neueste zuerst: Index 0 ist der juengste Eintrag im Kern. */
size_t host_history_fill(const simcore_world_t *world,
                         simcore_history_view_t *out, size_t max);
const char *host_history_kind_label(int32_t kind);
/* Eine Zeile je Eintrag; false, wenn der Kern den Index nicht hat. */
bool host_history_text(const simcore_world_t *world, uint32_t index,
                       char *out, size_t size);
/* Panel unten links; die Zeilen sind dieselben wie im JSON-Beleg. */
void host_history_panel_draw(const simcore_world_t *world);
/* Beleg fuer den Frame-Lauf: Zeilenzahl, Jahr und die angezeigten Zeilen. */
bool host_history_json(FILE *fh, const simcore_world_t *world);

#endif /* HOST_HISTORY_PANEL_H */
