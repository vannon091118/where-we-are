/* Gemeinsame Weltkarten und Ursachenzeile für M3.2 und M3.3. */
#include "ui_shared.h"
#include "font.h"
#include "ui_dump.h"

void host_ui_cause_label(const char *id, const char *text, Rectangle card) {
    Rectangle r = { card.x + 3, card.y + card.height - 10.0f,
                    card.width - 6, 10 };
    host_font_draw(text, r.x, r.y, 8, C_GOLD);
    host_ui_dump_add(id, "cause", r, text, 8, false, false, "", false, r);
}

void host_ui_object_card(const char *id, Rectangle r, const char *kind,
                         uint32_t object_id, bool selected) {
    DrawRectangleRec(r, selected ? (Color){ 44, 54, 64, 255 } : C_CARD);
    DrawRectangleLinesEx(r, 1, selected ? C_GOLD : (Color){ 45, 62, 78, 255 });
    if (selected) {
        DrawRectangleLinesEx((Rectangle){ r.x + 2, r.y + 2,
                             r.width - 4, r.height - 4 }, 1,
                             (Color){ 111, 92, 51, 255 });
    }
    host_ui_dump_add(id, "card", r, "", 0, selected, false, "", true, r);
    host_ui_dump_mark_object(kind, object_id, selected);
}