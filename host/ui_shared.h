/* Interne Zeichen- und Datenhelfer, die ui.c und ui_inspector.c teilen.
   Keine fachlichen Werte; alle Zahlen kommen aus simcore_* oder content/. */
#ifndef HOST_UI_SHARED_H
#define HOST_UI_SHARED_H

#include "raylib.h"
#include "simcore.h"
#include "generated_content.h"

#include <stdbool.h>

extern const Color C_TEXT;
extern const Color C_MUTED;
extern const Color C_GOLD;
extern const Color C_DIM;
extern const Color C_LINE;
extern const Color C_CARD;

void panel(const char *id, Rectangle r);
void label(const char *id, const char *text, float x, float y, float width,
           int size, Color color);
void host_ui_cause_label(const char *id, const char *text, Rectangle card);
void host_ui_object_card(const char *id, Rectangle r, const char *kind,
                         uint32_t object_id, bool selected);

const char *type_label(const char *key);
const char *resource_label(int32_t id);
const char *room_label(int32_t type);
const char *action_label(int32_t action);
const char *milli_text(int64_t value);

bool citizen_view(const simcore_world_t *world, uint32_t id,
                  simcore_citizen_view_t *out, uint32_t *out_index);
const host_site_def_t *site_def(uint32_t id);
bool site_is_workplace(const host_site_def_t *site);
bool worker_for_site(const simcore_world_t *world, uint32_t site_id,
                     simcore_citizen_view_t *out);

#endif
