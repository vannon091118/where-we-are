/* M3.3: Werkzeugleiste und Fußzeile. Alle Zustände kommen aus dem Kern. */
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

Rectangle host_toolbar_rect(int index) {
    Rectangle r = { 12.0f + (float)index * 90.0f, 214, 86, 14 };
    return r;
}

static void draw_toolbar_m32(const host_selection_t *selection) {
    panel("toolbar.panel", (Rectangle){ 8, 210, 464, 30 });
    const char *labels[] = { "Zeit", "Arbeit", "Bauen", "Karte", "Hilfe" };
    const char *reasons[] = {
        "M3.2: kein Zeitknopf", "M3.2: kein Arbeitsbefehl", "folgt M3.3",
        "folgt M3.5", "Fokus: Auswahl"
    };
    for (int i = 0; i < 5; ++i) {
        Rectangle r = host_toolbar_rect(i);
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

static void draw_toolbar_m33(const host_selection_t *selection,
                             const host_action_state_t *actions,
                             bool build_available) {
    panel("toolbar.panel", (Rectangle){ 8, 210, 464, 30 });
    const char *labels[] = { "Zeit", "Arbeit", "Bauen", "Karte", "Hilfe" };
    bool person = selection->kind == HOST_SELECT_CITIZEN;
    bool disabled[] = { true, !person, !build_available, true, true };
    bool focused[] = {
        false, actions && actions->tool == HOST_TOOL_WORK,
        actions && actions->tool == HOST_TOOL_BUILD, false, false
    };
    const char *reasons[] = {
        "nicht in M3.3", person ? "Arbeit zuweisen" : "Person waehlen",
        build_available ? "Weg am Bauplatz" : "Bauplatz belegt",
        "folgt M3.4", "Fokus: Arbeit/Bauen"
    };
    for (int i = 0; i < HOST_TOOLBAR_COUNT; ++i) {
        char id[32];
        snprintf(id, sizeof(id), "toolbar.%d", i);
        button(id, host_toolbar_rect(i), labels[i], focused[i], disabled[i],
               reasons[i]);
    }
    const char *reason = "FOKUS: ARBEIT/BAUEN · FIGUR, SITE, RAUM ODER BAUPLATZ";
    if (actions && actions->notice[0]) reason = actions->notice;
    else if (actions && actions->tool == HOST_TOOL_WORK)
        reason = "ARBEIT: PERSON GEWAEHLT · SITE ANKLICKEN";
    else if (actions && actions->tool == HOST_TOOL_BUILD)
        reason = "BAUEN: BAUPLATZ 7,0 ANKLICKEN · WEG 1 AST";
    label("toolbar.reason", reason, 12, 231, 456, 8,
          actions && actions->notice_ok ? C_GOLD : C_MUTED);
}

void host_ui_draw_toolbar(const host_selection_t *selection,
                          host_ui_mode_t mode,
                          const host_action_state_t *actions,
                          bool build_available) {
    if (mode == HOST_UI_M3_3) draw_toolbar_m33(selection, actions, build_available);
    else draw_toolbar_m32(selection);
}

void host_ui_draw_footer(const simcore_world_t *world, const char *hash,
                         host_layout_t layout, const char *sequence,
                         host_ui_mode_t mode) {
    char prefix[9] = "--------";
    for (int i = 0; i < 8 && hash && hash[i]; ++i) prefix[i] = hash[i];
    prefix[8] = 0;
    int64_t tick = 0;
    simcore_get_tick(world, &tick);
    label("footer.hash", TextFormat("START %s", prefix), 8, 243, 100, 8, C_DIM);
    label("footer.meta", TextFormat("%s · %s · TICK %lld · PIXEL OPERATOR 8/16",
          mode == HOST_UI_M3_3 ? "M3.3" : "M3.2",
          sequence ? sequence : "S0", (long long)tick), 110, 243, 300, 8, C_DIM);
    label("footer.scale", TextFormat("SKALA %dx", layout.scale),
          412, 255, 60, 8, C_DIM);
}
