/* M2-Ansicht: 480x270 virtuelle Fläche, ganzzahlig skaliert. */
#include "raylib.h"
#include "view.h"
#include "generated_content.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define UI_MARGIN 8

host_layout_t host_layout_for(int screen_w, int screen_h) {
    host_layout_t layout = { screen_w, screen_h, 1, 0, 0, 0, 0 };
    int scale_x = screen_w / HOST_VIEW_W;
    int scale_y = screen_h / HOST_VIEW_H;
    layout.scale = scale_x < scale_y ? scale_x : scale_y;
    if (layout.scale < 1) layout.scale = 1;
    layout.width = HOST_VIEW_W * layout.scale;
    layout.height = HOST_VIEW_H * layout.scale;
    layout.x = (screen_w - layout.width) / 2;
    layout.y = (screen_h - layout.height) / 2;
    return layout;
}

bool host_screen_to_virtual(Vector2 screen, host_layout_t layout, Vector2 *out) {
    if (screen.x < (float)layout.x || screen.x >= (float)(layout.x + layout.width)
        || screen.y < (float)layout.y || screen.y >= (float)(layout.y + layout.height)) {
        return false;
    }
    out->x = (screen.x - (float)layout.x) / (float)layout.scale;
    out->y = (screen.y - (float)layout.y) / (float)layout.scale;
    return true;
}

void host_present(RenderTexture2D target, host_layout_t layout) {
    ClearBackground((Color){ 8, 10, 14, 255 });
    Rectangle source = { 0, 0, (float)HOST_VIEW_W, (float)-HOST_VIEW_H };
    Rectangle dest = {
        (float)layout.x, (float)layout.y,
        (float)layout.width, (float)layout.height
    };
    DrawTexturePro(target.texture, source, dest, (Vector2){ 0, 0 }, 0.0f, WHITE);
    DrawRectangleLines(layout.x - 1, layout.y - 1, layout.width + 2,
                       layout.height + 2, (Color){ 58, 72, 86, 255 });
}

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

static void hash_prefix(char out[9], const char *hash) {
    for (int i = 0; i < 8; ++i) out[i] = hash && hash[i] ? hash[i] : '-';
    out[8] = 0;
}

static const char *action_text(int action) {
    switch (action) {
    case SIMCORE_CITIZEN_WORK: return "arbeitet";
    case SIMCORE_CITIZEN_TO_FOOD: return "isst gleich";
    case SIMCORE_CITIZEN_EATING: return "isst";
    case SIMCORE_CITIZEN_TO_REST: return "ruht gleich";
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

static const char *site_label(const char *key) {
    if (strcmp(key, "store_tent") == 0) return "Lager";
    if (strcmp(key, "tree") == 0) return "Baum";
    if (strcmp(key, "stone_scatter") == 0) return "Stein";
    if (strcmp(key, "bush") == 0) return "Busch";
    if (strcmp(key, "ore_node") == 0) return "Erz";
    if (strcmp(key, "coal_node") == 0) return "Kohle";
    if (strcmp(key, "clear_ground") == 0) return "Boden";
    if (strcmp(key, "firepit") == 0) return "Feuer";
    if (strcmp(key, "field") == 0) return "Feld";
    return key;
}

static void panel(Rectangle rect, Color border) {
    DrawRectangleRec(rect, (Color){ 26, 33, 44, 255 });
    DrawRectangleLinesEx(rect, 1, border);
}

static void button(Rectangle rect, const char *label, bool hot) {
    DrawRectangleRec(rect, hot ? (Color){ 54, 70, 82, 255 }
                               : (Color){ 34, 44, 56, 255 });
    DrawRectangleLinesEx(rect, 1, hot ? (Color){ 210, 184, 112, 255 }
                                      : (Color){ 88, 108, 124, 255 });
    draw_text(label, (int)rect.x + 8, (int)rect.y + 7, 8,
              hot ? (Color){ 246, 224, 174, 255 }
                  : (Color){ 218, 222, 214, 255 });
}

static Rectangle step1_rect(void) {
    return (Rectangle){ 8, 222, 64, 22 };
}

static Rectangle step12_rect(void) {
    return (Rectangle){ 76, 222, 70, 22 };
}

static Rectangle citizen_rect(uint32_t id) {
    return (Rectangle){ 332, 88 + (float)(id - 1) * 25.0f, 136, 24 };
}

bool host_hit_step1(Vector2 p) {
    return CheckCollisionPointRec(p, step1_rect());
}

bool host_hit_step12(Vector2 p) {
    return CheckCollisionPointRec(p, step12_rect());
}

bool host_hit_citizen(Vector2 p, uint32_t *out_citizen) {
    for (uint32_t id = 1; id <= 5; ++id) {
        if (CheckCollisionPointRec(p, citizen_rect(id))) {
            if (out_citizen) *out_citizen = id;
            return true;
        }
    }
    return false;
}

Vector2 host_step1_center(void) {
    Rectangle r = step1_rect();
    return (Vector2){ r.x + r.width / 2.0f, r.y + r.height / 2.0f };
}

Vector2 host_step12_center(void) {
    Rectangle r = step12_rect();
    return (Vector2){ r.x + r.width / 2.0f, r.y + r.height / 2.0f };
}

Vector2 host_citizen_center(uint32_t citizen_id) {
    Rectangle r = citizen_rect(citizen_id);
    return (Vector2){ r.x + r.width / 2.0f, r.y + r.height / 2.0f };
}

void host_draw_scene(simcore_world_t *world, int ticks_done, uint32_t selected,
                     const char *start_hash, const char *current_hash,
                     host_layout_t layout) {
    ClearBackground((Color){ 16, 20, 28, 255 });
    draw_text("WHERE WE ARE", UI_MARGIN, 5, 16, (Color){ 232, 226, 206, 255 });
    draw_text("M2 - 480x270 - bedienbar", UI_MARGIN, 23, 7,
              (Color){ 150, 172, 188, 255 });
    draw_text("simcore C-ABI", 392, 6, 7, (Color){ 150, 172, 188, 255 });

    int64_t tick = 0;
    int64_t day = 0;
    simcore_get_tick(world, &tick);
    simcore_get_day(world, &day);
    simcore_provisions_view_t provisions = { 0 };
    simcore_get_provisions(world, &provisions);
    simcore_status_view_t status = { 0 };
    simcore_get_status(world, &status);
    int64_t food = host_total_amount(world, HOST_FOOD_RESOURCE);
    int64_t branch = host_total_amount(world, HOST_BRANCH_RESOURCE);

    panel((Rectangle){ 8, 36, 108, 30 }, (Color){ 64, 86, 106, 255 });
    draw_text("TAG / TICK", 12, 39, 6, (Color){ 150, 170, 184, 255 });
    draw_text(TextFormat("%lld / %lld", (long long)day, (long long)tick),
              12, 48, 12, (Color){ 236, 230, 210, 255 });
    panel((Rectangle){ 120, 36, 108, 30 }, (Color){ 64, 86, 106, 255 });
    draw_text("BUERGER", 124, 39, 6, (Color){ 150, 170, 184, 255 });
    draw_text(TextFormat("%u", provisions.citizens), 124, 48, 12,
              (Color){ 236, 230, 210, 255 });
    draw_text(status.game_over ? "beendet" : "spielt", 148, 52, 7,
              status.game_over ? (Color){ 220, 110, 100, 255 }
                               : (Color){ 126, 198, 142, 255 });
    panel((Rectangle){ 232, 36, 108, 30 }, (Color){ 64, 86, 106, 255 });
    draw_text("LAGER", 236, 39, 6, (Color){ 150, 170, 184, 255 });
    draw_text(TextFormat("B %s", milli_text(food)), 236, 48, 8,
              (Color){ 230, 206, 150, 255 });
    draw_text(TextFormat("A %s", milli_text(branch)), 286, 48, 8,
              (Color){ 184, 200, 170, 255 });
    panel((Rectangle){ 344, 36, 128, 30 }, (Color){ 64, 86, 106, 255 });
    draw_text("HASH JETZT", 348, 39, 6, (Color){ 150, 170, 184, 255 });
    char current_prefix[9];
    hash_prefix(current_prefix, current_hash);
    draw_text(current_prefix, 348, 49, 9, (Color){ 216, 220, 208, 255 });
    draw_text(TextFormat("%d Ticks", ticks_done), 398, 49, 7,
              (Color){ 150, 170, 184, 255 });

    panel((Rectangle){ 8, 72, 312, 142 }, (Color){ 72, 96, 116, 255 });
    draw_text("STAETTEN - KERNWERTE", 12, 76, 7, (Color){ 150, 170, 184, 255 });
    for (size_t i = 0; i < HOST_SITE_COUNT; ++i) {
        const host_site_def_t *site = &HOST_SITES[i];
        int x = 12 + (int)(i % 3) * 100;
        int y = 90 + (int)(i / 3) * 42;
        DrawRectangle(x, y, 96, 38, (Color){ 21, 28, 37, 255 });
        DrawRectangleLines(x, y, 96, 38, (Color){ 58, 78, 96, 255 });
        draw_text(TextFormat("#%u %s", site->id, site_label(site->type_key)),
                  x + 4, y + 3, 7, (Color){ 206, 214, 214, 255 });
        if (site->id == HOST_STORE_SITE) {
            draw_text(TextFormat("B %s", milli_text(site_amount(world, site->id,
                      HOST_FOOD_RESOURCE))), x + 4, y + 15, 8,
                      (Color){ 230, 206, 150, 255 });
            draw_text(TextFormat("A %s", milli_text(site_amount(world, site->id,
                      HOST_BRANCH_RESOURCE))), x + 4, y + 26, 7,
                      (Color){ 184, 200, 170, 255 });
        } else if (site->primary_resource >= 0) {
            draw_text(TextFormat("%s %s", resource_label(site->primary_resource),
                      milli_text(site_amount(world, site->id, site->primary_resource))),
                      x + 4, y + 17, 8, (Color){ 220, 210, 180, 255 });
        } else {
            draw_text("leer", x + 4, y + 17, 8, (Color){ 150, 160, 164, 255 });
        }
    }

    panel((Rectangle){ 328, 72, 144, 142 }, (Color){ 72, 96, 116, 255 });
    draw_text("BUERGER - AUSWAHL", 332, 76, 7, (Color){ 150, 170, 184, 255 });
    uint32_t citizens = 0;
    simcore_get_citizen_count(world, &citizens);
    for (uint32_t id = 1; id <= citizens && id <= 5; ++id) {
        simcore_citizen_view_t c = { 0 };
        if (simcore_get_citizen(world, id - 1, &c) != SIMCORE_OK) continue;
        bool chosen = c.id == selected;
        Rectangle row = citizen_rect(id);
        DrawRectangleRec(row, chosen ? (Color){ 43, 52, 66, 255 }
                                     : (Color){ 21, 28, 37, 255 });
        DrawRectangleLinesEx(row, 1, chosen ? (Color){ 210, 184, 112, 255 }
                                            : (Color){ 58, 78, 96, 255 });
        draw_text(TextFormat("P%u %s", c.id, action_text(c.action)),
                  (int)row.x + 4, (int)row.y + 2, 7,
                  chosen ? (Color){ 246, 224, 174, 255 }
                         : (Color){ 226, 220, 200, 255 });
        draw_text(TextFormat("H%d  R%d", c.hunger, c.rest),
                  (int)row.x + 4, (int)row.y + 10, 7,
                  (Color){ 170, 184, 188, 255 });
        draw_text(TextFormat("A#%u  Z%u", c.workplace, c.work_cycles),
                  (int)row.x + 72, (int)row.y + 10, 6,
                  (Color){ 146, 166, 172, 255 });
    }

    button(step1_rect(), "+1 Tick", false);
    button(step12_rect(), "+12 Ticks", false);
    if (selected >= 1 && selected <= citizens) {
        simcore_citizen_view_t chosen = { 0 };
        if (simcore_get_citizen(world, selected - 1, &chosen) == SIMCORE_OK) {
            draw_text(TextFormat("P%u gewaehlt - H%d R%d - A#%u Z%u",
                      chosen.id, chosen.hunger, chosen.rest,
                      chosen.workplace, chosen.work_cycles),
                      154, 225, 7, (Color){ 246, 224, 174, 255 });
        }
    } else {
        draw_text("keine Auswahl - Buerger anklicken", 154, 225, 7,
                  (Color){ 170, 184, 188, 255 });
    }

    draw_text("Maus: +1/+12/Buerger   LEER +1   RECHTS +12   1-5 waehlen",
              8, 248, 6, (Color){ 124, 146, 160, 255 });
    char start_prefix[9], now_prefix[9];
    hash_prefix(start_prefix, start_hash);
    hash_prefix(now_prefix, current_hash);
    draw_text(TextFormat("START %s  JETZT %s", start_prefix, now_prefix),
              8, 258, 6, (Color){ 140, 160, 170, 255 });
    draw_text(TextFormat("SKALA %dx", layout.scale), 424, 258, 6,
              (Color){ 140, 160, 170, 255 });
}

bool host_export_png(const char *path) {
    Image screen = LoadImageFromScreen();
    bool ok = ExportImage(screen, path);
    UnloadImage(screen);
    return ok;
}
