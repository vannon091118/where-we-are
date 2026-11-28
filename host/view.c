/* M1-Darstellung: liest nur Kern-Views und generierte Anzeige-Daten. */
#include "raylib.h"
#include "view.h"
#include "generated_content.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

int64_t host_total_amount(const simcore_world_t *world, int32_t resource) {
    int64_t value = 0;
    if (resource >= 0) {
        simcore_get_resource(world, (simcore_resource_t)resource, &value);
    }
    return value;
}

static int64_t site_amount(const simcore_world_t *world, uint32_t site,
                           int32_t resource) {
    int64_t value = 0;
    if (resource >= 0) {
        simcore_get_site_resource(world, site, (simcore_resource_t)resource, &value);
    }
    return value;
}

static void ascii_copy(char *dst, size_t cap, const char *src) {
    size_t out = 0;
    for (size_t i = 0; src[i] && out + 1 < cap;) {
        unsigned char c = (unsigned char)src[i];
        if (c < 0x80) {
            dst[out++] = (char)c;
            i++;
        } else if (c == 0xC3 && src[i + 1]) {
            unsigned char n = (unsigned char)src[i + 1];
            const char *rep = "?";
            if (n == 0xA4) rep = "ae";
            else if (n == 0xB6) rep = "oe";
            else if (n == 0xBC) rep = "ue";
            else if (n == 0x84) rep = "Ae";
            else if (n == 0x96) rep = "Oe";
            else if (n == 0x9C) rep = "Ue";
            else if (n == 0x9F) rep = "ss";
            for (const char *p = rep; *p && out + 1 < cap; ++p) dst[out++] = *p;
            i += 2;
        } else {
            dst[out++] = '?';
            i++;
        }
    }
    dst[out] = 0;
}

static void draw_text(const char *text, int x, int y, int size, Color color) {
    char buf[256];
    ascii_copy(buf, sizeof(buf), text);
    DrawText(buf, x, y, size, color);
}

static const char *milli_text(int64_t value) {
    static char buffers[8][32];
    static int slot = 0;
    char *buf = buffers[slot];
    slot = (slot + 1) % 8;
    bool neg = value < 0;
    uint64_t v = neg ? (uint64_t)(-value) : (uint64_t)value;
    snprintf(buf, 32, "%s%llu,%01llu", neg ? "-" : "",
             (unsigned long long)(v / 1000),
             (unsigned long long)((v % 1000) / 100));
    return buf;
}

static const char *action_text(int action) {
    switch (action) {
    case SIMCORE_CITIZEN_WORK: return "arbeitet";
    case SIMCORE_CITIZEN_TO_FOOD: return "geht essen";
    case SIMCORE_CITIZEN_EATING: return "isst";
    case SIMCORE_CITIZEN_TO_REST: return "geht ruhen";
    case SIMCORE_CITIZEN_RESTING: return "ruht";
    default: return "blockiert";
    }
}

static const char *resource_label(int32_t id) {
    for (size_t i = 0; i < HOST_RESOURCE_COUNT; ++i) {
        if (HOST_RESOURCES[i].id == id) return HOST_RESOURCES[i].display;
    }
    return "?";
}

static void draw_panel(Rectangle rect, Color border) {
    DrawRectangleRec(rect, (Color){ 26, 33, 44, 255 });
    DrawRectangleLinesEx(rect, 1, border);
}

void host_draw_scene(simcore_world_t *world, int ticks_done,
                     const char *start_hash, const char *end_hash) {
    ClearBackground((Color){ 18, 22, 30, 255 });
    draw_text("WHERE WE ARE", 40, 22, 30, (Color){ 232, 226, 206, 255 });
    draw_text("M1 Host-Sequenz ueber simcore C-ABI", 40, 58, 17,
              (Color){ 156, 180, 196, 255 });
    draw_text("Raylib 5.5  /  OpenGL 2.1", 940, 32, 17,
              (Color){ 156, 180, 196, 255 });

    int64_t tick = 0;
    int64_t day = 0;
    simcore_get_tick(world, &tick);
    simcore_get_day(world, &day);
    simcore_provisions_view_t provisions = { 0 };
    simcore_get_provisions(world, &provisions);
    int64_t food = host_total_amount(world, HOST_FOOD_RESOURCE);
    int64_t branch = host_total_amount(world, HOST_BRANCH_RESOURCE);

    draw_panel((Rectangle){ 40, 92, 270, 68 }, (Color){ 64, 86, 106, 255 });
    draw_text("TAG / TICK", 55, 101, 15, (Color){ 150, 170, 184, 255 });
    draw_text(TextFormat("%lld / %lld", (long long)day, (long long)tick),
              55, 123, 24, (Color){ 236, 230, 210, 255 });
    draw_panel((Rectangle){ 322, 92, 270, 68 }, (Color){ 64, 86, 106, 255 });
    draw_text("BEWOHNER", 337, 101, 15, (Color){ 150, 170, 184, 255 });
    draw_text(TextFormat("%u", provisions.citizens), 337, 123, 24,
              (Color){ 236, 230, 210, 255 });
    simcore_status_view_t status = { 0 };
    simcore_get_status(world, &status);
    draw_text(status.game_over ? "STATUS beendet" : "STATUS spielt", 445, 129, 15,
              status.game_over ? (Color){ 220, 110, 100, 255 }
                               : (Color){ 126, 198, 142, 255 });
    draw_panel((Rectangle){ 604, 92, 310, 68 }, (Color){ 64, 86, 106, 255 });
    draw_text("LAGER BEEREN", 619, 101, 15, (Color){ 150, 170, 184, 255 });
    draw_text(milli_text(food), 619, 123, 24, (Color){ 236, 230, 210, 255 });
    draw_text("AST", 790, 101, 15, (Color){ 150, 170, 184, 255 });
    draw_text(milli_text(branch), 790, 123, 24, (Color){ 236, 230, 210, 255 });
    draw_panel((Rectangle){ 926, 92, 314, 68 }, (Color){ 64, 86, 106, 255 });
    draw_text("SEQUENZ", 941, 101, 15, (Color){ 150, 170, 184, 255 });
    draw_text(TextFormat("%d / %d Ticks", ticks_done, HOST_TICKS), 941, 123, 22,
              (Color){ 236, 230, 210, 255 });

    draw_panel((Rectangle){ 40, 178, 760, 398 }, (Color){ 72, 96, 116, 255 });
    draw_text("STAETTEN - WERTE AUS DEM KERN", 56, 188, 16,
              (Color){ 150, 170, 184, 255 });
    for (size_t i = 0; i < HOST_SITE_COUNT; ++i) {
        const host_site_def_t *site = &HOST_SITES[i];
        int col = (int)(i % 3);
        int row = (int)(i / 3);
        int x = 56 + col * 246;
        int y = 216 + row * 112;
        DrawRectangle(x, y, 232, 100, (Color){ 22, 29, 38, 255 });
        DrawRectangleLines(x, y, 232, 100, (Color){ 60, 80, 98, 255 });
        draw_text(TextFormat("#%u  %s", site->id, site->type_key), x + 10, y + 8, 16,
                  (Color){ 206, 214, 214, 255 });
        if (site->id == HOST_STORE_SITE) {
            draw_text(TextFormat("Beeren %s", milli_text(site_amount(world, site->id,
                      HOST_FOOD_RESOURCE))), x + 10, y + 36, 17,
                      (Color){ 230, 206, 150, 255 });
            draw_text(TextFormat("Ast %s", milli_text(site_amount(world, site->id,
                      HOST_BRANCH_RESOURCE))), x + 10, y + 62, 17,
                      (Color){ 184, 200, 170, 255 });
        } else if (site->primary_resource >= 0) {
            draw_text(TextFormat("%s %s", resource_label(site->primary_resource),
                      milli_text(site_amount(world, site->id, site->primary_resource))),
                      x + 10, y + 40, 18, (Color){ 220, 210, 180, 255 });
            draw_text(TextFormat("Feld %d / %d", site->x, site->y), x + 10, y + 70, 14,
                      (Color){ 124, 144, 156, 255 });
        } else {
            draw_text("kein Bestand", x + 10, y + 42, 17,
                      (Color){ 150, 160, 164, 255 });
        }
    }

    draw_panel((Rectangle){ 820, 178, 420, 398 }, (Color){ 72, 96, 116, 255 });
    draw_text("BEWOHNER - KERN-SICHT", 836, 188, 16,
              (Color){ 150, 170, 184, 255 });
    uint32_t citizens = 0;
    simcore_get_citizen_count(world, &citizens);
    for (uint32_t i = 0; i < citizens && i < 5; ++i) {
        simcore_citizen_view_t c = { 0 };
        if (simcore_get_citizen(world, i, &c) != SIMCORE_OK) continue;
        int y = 218 + (int)i * 68;
        DrawRectangle(836, y, 388, 58, (Color){ 22, 29, 38, 255 });
        DrawRectangleLines(836, y, 388, 58, (Color){ 60, 80, 98, 255 });
        draw_text(TextFormat("P%u  %s", c.id, action_text(c.action)),
                  848, y + 6, 16, (Color){ 226, 220, 200, 255 });
        draw_text(TextFormat("Hunger %d   Ruhe %d", c.hunger, c.rest),
                  848, y + 26, 15, (Color){ 170, 184, 188, 255 });
        draw_text(TextFormat("Arbeit #%u   Zyklen %u", c.workplace, c.work_cycles),
                  848, y + 43, 13, (Color){ 146, 166, 172, 255 });
    }

    float ratio = (float)ticks_done / (float)HOST_TICKS;
    if (ratio < 0.0f) ratio = 0.0f;
    if (ratio > 1.0f) ratio = 1.0f;
    DrawRectangle(40, 594, 1200, 26, (Color){ 28, 36, 48, 255 });
    DrawRectangle(40, 594, (int)(1200.0f * ratio), 26,
                  ticks_done >= HOST_TICKS ? (Color){ 112, 190, 134, 255 }
                                           : (Color){ 190, 154, 82, 255 });
    DrawRectangleLines(40, 594, 1200, 26, (Color){ 88, 112, 132, 255 });
    draw_text(TextFormat("Sequenz %d / %d - Tag %lld", ticks_done, HOST_TICKS,
              (long long)day), 54, 599, 16, (Color){ 238, 232, 212, 255 });

    draw_text(TextFormat("Start-Hash %s", start_hash), 40, 632, 14,
              (Color){ 140, 160, 170, 255 });
    if (end_hash[0]) {
        draw_text(TextFormat("End-Hash   %s", end_hash), 40, 652, 14,
                  (Color){ 140, 160, 170, 255 });
        draw_text("Ziel: Tag 1, Ressource veraendert, Hash gleich simcore_cli", 40, 676, 15,
                  (Color){ 126, 198, 142, 255 });
    } else {
        draw_text("Ziel: Tag 1 erreichen, dann End-Hash und PNG schreiben", 40, 654, 15,
                  (Color){ 176, 184, 170, 255 });
    }
}

bool host_export_png(const char *path) {
    Image screen = LoadImageFromScreen();
    bool ok = ExportImage(screen, path);
    UnloadImage(screen);
    return ok;
}
