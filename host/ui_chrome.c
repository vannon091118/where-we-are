/* M3.2: Werkzeugleiste und Fußzeile. Alle Zustände kommen aus dem Kern. */
#include "ui_shared.h"
#include "ui_chrome.h"
#include "font.h"
#include "ui_dump.h"

#include <stdio.h>

static void button(const char *id, Rectangle r, const char *text, bool focused,
                   bool disabled, const char *reason) {
    Color border = focused ? C_GOLD : (disabled ? C_DIM : C_LINE);
    DrawRectangleRec(r, focused ? (Color){ 45, 55, 66, 255 } : C_CARD);
    DrawRectangleLinesEx(r, 1, border);
    host_font_draw(text, r.x + 5, r.y + 3, 8,
                   disabled ? C_DIM : (focused ? C_GOLD : C_TEXT));
    host_ui_dump_add(id, "button", r, text, 8, focused, disabled, reason,
                     true, r);
}

void host_ui_draw_toolbar(const host_selection_t *selection) {
    panel("toolbar.panel", (Rectangle){ 8, 210, 464, 30 });
    const char *labels[] = { "Zeit", "Arbeit", "Bauen", "Karte", "Hilfe" };
    const char *reasons[] = {
        "M3.2: kein Zeitknopf", "M3.2: kein Arbeitsbefehl", "folgt M3.3",
        "folgt M3.5", "Fokus: Auswahl"
    };
    for (int i = 0; i < 5; ++i) {
        Rectangle r = { 12.0f + (float)i * 90.0f, 214, 86, 14 };
        char id[32];
        snprintf(id, sizeof(id), "toolbar.%d", i);
        bool focused = selection->kind == HOST_SELECT_NONE && i == 4;
        button(id, r, labels[i], focused, true, reasons[i]);
    }
    label("toolbar.reason",
          selection->kind == HOST_SELECT_NONE
              ? "FOKUS: HILFE · FIGUR, SITE ODER RAUM ANKLICKEN"
              : "FOKUS: WELTOBJEKT · WERKZEUGE GESPERRT",
          12, 231, 456, 8, C_MUTED);
}

void host_ui_draw_footer(const simcore_world_t *world, const char *hash,
                         host_layout_t layout, const char *sequence) {
    char prefix[9] = "--------";
    for (int i = 0; i < 8 && hash && hash[i]; ++i) prefix[i] = hash[i];
    prefix[8] = 0;
    int64_t tick = 0;
    simcore_get_tick(world, &tick);
    label("footer.hash", TextFormat("START %s", prefix), 8, 243, 100, 8, C_DIM);
    label("footer.meta", TextFormat("M3.2 · %s · TICK %lld · PIXEL OPERATOR 8/16",
          sequence ? sequence : "S0", (long long)tick), 110, 243, 300, 8, C_DIM);
    label("footer.scale", TextFormat("SKALA %dx", layout.scale),
          412, 255, 60, 8, C_DIM);
}
