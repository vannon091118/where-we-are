/* M5-HUD: Tick, Referenzhash, Tag, Buerger, Lager, Lage und Ereignisse.
   Alle Werte kommen aus Kern-Views; die Zeile ist reine Anzeige. */
#include "world_hud.h"
#include "font.h"
#include "generated_content.h"
#include "ui_shared.h"
#include "view.h"

#include <stdio.h>

void host_world_hud_draw(const host_world_view_t *view,
                         const simcore_world_t *world) {
    if (!view || !world || !view->hud || !host_font_ready()) return;
    char line[192];
    int64_t tick = 0;
    DrawRectangle(0, 0, HOST_VIEW_W, 36, (Color){ 8, 10, 14, 200 });
    simcore_get_tick(world, &tick);
    snprintf(line, sizeof(line), "Tick %lld  Zoom %3.0f%%  Stätte %u",
             (long long)tick, view->camera.zoom * 100.0f,
             view->selected_site);
    host_font_draw(line, 6.0f, 6.0f, 8, (Color){ 232, 196, 108, 255 });
    snprintf(line, sizeof(line), "M5.0 %s",
             view->m5_hash[0] ? view->m5_hash : "---");
    host_font_draw(line, 6.0f, 16.0f, 8, (Color){ 232, 196, 108, 255 });
    int64_t day = 0;
    uint32_t citizens = 0, events = 0;
    simcore_provisions_view_t provisions = { 0 };
    simcore_get_day(world, &day);
    simcore_get_citizen_count(world, &citizens);
    simcore_get_event_count(world, &events);
    simcore_get_provisions(world, &provisions);
    const char *level = provisions.level == 0 ? "ruhig" :
                        provisions.level == 1 ? "knapp" :
                        provisions.level == 2 ? "Hunger" :
                        provisions.level == 3 ? "Schwäche" : "Sterben";
    snprintf(line, sizeof(line), "Tag %lld  Bürger %u  Lager %s  %s  Ereignisse %u",
             (long long)day, citizens,
             milli_text(host_total_amount(world, HOST_FOOD_RESOURCE)),
             level, events);
    host_font_draw(line, 6.0f, 26.0f, 8, (Color){ 170, 180, 190, 255 });
}
