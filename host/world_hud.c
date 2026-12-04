/* M5-HUD: Kalender, Tick, Buerger, Raeume, Lager, Lage und die vollstaendige
   Weltkarte mit Besitz und Bevoelkerung der zwoelf Regionen. */
#include "world_hud.h"
#include "font.h"
#include "generated_content.h"
#include "history_panel.h"
#include "ui_shared.h"
#include "view.h"

#include <stdio.h>

static Color terrain_color(int32_t terrain) {
    switch (terrain) {
        case SIMCORE_TERRAIN_FOREST: return (Color){ 46, 92, 54, 255 };
        case SIMCORE_TERRAIN_HILLS: return (Color){ 122, 106, 72, 255 };
        case SIMCORE_TERRAIN_MOUNTAIN: return (Color){ 112, 112, 118, 255 };
        case SIMCORE_TERRAIN_COAST: return (Color){ 76, 120, 138, 255 };
        case SIMCORE_TERRAIN_WETLAND: return (Color){ 64, 104, 96, 255 };
        default: return (Color){ 96, 128, 64, 255 };
    }
}

static Color region_color(int32_t faction) {
    switch (faction) {
        case SIMCORE_FACTION_PLAYER: return (Color){ 214, 128, 48, 255 };
        case SIMCORE_FACTION_CROWN: return (Color){ 178, 64, 58, 255 };
        case SIMCORE_FACTION_HAVEN: return (Color){ 62, 138, 84, 255 };
        case SIMCORE_FACTION_MARCH: return (Color){ 128, 78, 156, 255 };
        default: return (Color){ 58, 62, 70, 255 };
    }
}

void host_world_hud_draw(const host_world_view_t *view,
                         const simcore_world_t *world) {
    if (!view || !world || !view->hud || !host_font_ready()) return;
    char line[192];
    int64_t tick = 0;
    DrawRectangle(0, 0, HOST_VIEW_W, 46, (Color){ 8, 10, 14, 200 });
    simcore_get_tick(world, &tick);
    snprintf(line, sizeof(line), "Tick %lld  Zoom %3.0f%%  Stätte %u",
             (long long)tick, view->camera.zoom * 100.0f,
             view->selected_site);
    host_font_draw(line, 6.0f, 6.0f, 8, (Color){ 232, 196, 108, 255 });
    snprintf(line, sizeof(line), "M5.0 %s",
             view->m5_hash[0] ? view->m5_hash : "---");
    host_font_draw(line, 6.0f, 16.0f, 8, (Color){ 232, 196, 108, 255 });
    int64_t day = 0;
    uint32_t citizens = 0, rooms = 0;
    simcore_provisions_view_t provisions = { 0 };
    simcore_get_day(world, &day);
    simcore_get_citizen_count(world, &citizens);
    simcore_get_room_count(world, &rooms);
    simcore_get_provisions(world, &provisions);
    const char *level = provisions.level == 0 ? "ruhig" :
                        provisions.level == 1 ? "knapp" :
                        provisions.level == 2 ? "Hunger" :
                        provisions.level == 3 ? "Schwäche" : "Sterben";
    int64_t hour = (tick % HOST_TICKS_PER_DAY) * HOST_TICK_MINUTES / 60;
    int64_t minute = (tick % HOST_TICKS_PER_DAY) * HOST_TICK_MINUTES % 60;
    /* Das Jahr kommt aus dem Kern; der Host zaehlt es nicht selbst. */
    int32_t jahr = 0;
    if (simcore_get_year(world, &jahr) != SIMCORE_OK) jahr = 0;
    int64_t monat = (day % 360) / 30 + 1;
    int64_t tag = day % 30 + 1;
    uint32_t welt_population = 0, welt_sites = 0;
    uint32_t regions_early = 0;
    simcore_get_region_count(world, &regions_early);
    for (uint32_t i = 0; i < regions_early; ++i) {
        simcore_region_view_t r = { 0 };
        if (simcore_get_region(world, i, &r) != SIMCORE_OK) continue;
        welt_population += r.population;
        welt_sites += r.sites;
    }
    snprintf(line, sizeof(line),
             "Jahr %d · Monat %lld · Tag %lld · %02lld:%02lld  "
             "Bürger %u  Räume %u  Welt %u/%u  Lager %s  %s",
             (int)jahr, (long long)monat, (long long)tag,
             (long long)hour, (long long)minute, citizens, rooms,
             welt_population, welt_sites,
             milli_text(host_total_amount(world, HOST_FOOD_RESOURCE)), level);
    host_font_draw(line, 6.0f, 26.0f, 8, (Color){ 170, 180, 190, 255 });
    snprintf(line, sizeof(line), "Tote %u · Ankünfte %u · hungrig %u/%u",
             provisions.deaths, provisions.arrivals, provisions.hungry,
             citizens);
    host_font_draw(line, 6.0f, 36.0f, 8, (Color){ 206, 148, 138, 255 });
    /* Die Chronik kommt aus dem Kern; das Panel zeigt dieselben Zeilen, die der
       Frame-Beleg als JSON schreibt. */
    host_history_panel_draw(world);

    /* Vollstaendige Welt: vier Spalten, drei Reihen, Farbe ist der Besitz.
       Die Karte sitzt in derselben Ansicht, nicht in einem zweiten Fenster. */
    uint32_t regions = 0;
    simcore_get_region_count(world, &regions);
    if (regions > 0) {
        const int cell_w = 28, cell_h = 20, gap = 2;
        int left = HOST_VIEW_W - 4 * (cell_w + gap) - 6;
        int top = 58;
        DrawRectangle(left - 4, top - 12, 4 * (cell_w + gap) + 8,
                      3 * (cell_h + gap) + 28, (Color){ 8, 10, 14, 190 });
        host_font_draw("WELT", left, top - 10, 8,
                       (Color){ 232, 196, 108, 255 });
        for (uint32_t i = 0; i < regions && i < 12; ++i) {
            simcore_region_view_t region = { 0 };
            if (simcore_get_region(world, i, &region) != SIMCORE_OK) continue;
            int x = left + region.col * (cell_w + gap);
            int y = top + region.row * (cell_h + gap);
            DrawRectangle(x, y, cell_w, cell_h, terrain_color(region.terrain));
            DrawRectangleLines(x, y, cell_w, cell_h,
                               region_color(region.faction));
            if (region.faction == SIMCORE_FACTION_PLAYER) {
                DrawRectangleLines(x - 1, y - 1, cell_w + 2, cell_h + 2,
                                   (Color){ 240, 180, 70, 255 });
                DrawRectangle(x + 2, y + 2, 6, 6,
                              (Color){ 255, 140, 0, 255 });
            }
            char pop[16];
            if (region.population >= 1000) {
                snprintf(pop, sizeof(pop), "%uk", region.population / 1000);
            } else {
                snprintf(pop, sizeof(pop), "%u", region.population);
            }
            Color ink = region.faction == SIMCORE_FACTION_PLAYER
                ? (Color){ 28, 20, 10, 255 } : (Color){ 238, 238, 232, 255 };
            host_font_draw(pop, (float)(x + 3), (float)(y + 7), 8, ink);
        }
        static const char *abbr[5] = { "FR", "SP", "KR", "HV", "MA" };
        int lx = left;
        int ly = top + 3 * (cell_h + gap) + 2;
        for (int f = 0; f < 5; ++f) {
            DrawRectangle(lx, ly, 4, 4, region_color(f));
            host_font_draw(abbr[f], (float)(lx + 5), (float)(ly - 2), 8,
                           (Color){ 200, 205, 210, 255 });
            lx += 20;
        }
        /* Sichtbare Spur: ein Pixel je Buerger, ein Punkt je Raum, darunter
           Tote und Ankuenfte als Balken. Die reinen Farben sind der
           Maschinenbeleg; der Verifier zaehlt sie im PNG. */
        int ty = top + 3 * (cell_h + gap) + 28;
        DrawRectangle(left - 4, ty - 12, 4 * (cell_w + gap) + 8, 86,
                      (Color){ 8, 10, 14, 200 });
        host_font_draw("SPUR", left, ty - 10, 8,
                       (Color){ 232, 196, 108, 255 });
        for (uint32_t i = 0; i < citizens && i < 30; ++i) {
            DrawRectangle(left + 2 + (int)(i % 10u) * 5,
                          ty + 2 + (int)(i / 10u) * 5, 4, 4,
                          (Color){ 255, 105, 180, 255 });
        }
        for (uint32_t i = 0; i < rooms && i < 10; ++i) {
            DrawRectangle(left + 58 + (int)i * 7, ty + 2, 5, 5,
                          (Color){ 0, 255, 255, 255 });
        }
        int deaths_w = (int)(provisions.deaths / 10u);
        if (deaths_w > 100) deaths_w = 100;
        DrawRectangle(left + 2, ty + 24, deaths_w, 4,
                      (Color){ 255, 0, 0, 255 });
        int arrivals_w = (int)(provisions.arrivals / 10u);
        if (arrivals_w > 100) arrivals_w = 100;
        DrawRectangle(left + 2, ty + 30, arrivals_w, 4,
                      (Color){ 255, 255, 0, 255 });
    }
}
