/* M3-UI-Schale: Status, Auswahl, Arbeit und Ereignisse aus Kern-Views.
   Die Datei zeichnet und liefert Hitboxen; sie entscheidet keine Regel. */
#include "raylib.h"
#include "view.h"
#include "generated_content.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define UI_MARGIN 8
#define SITE_COLS 3
#define SITE_ROWS 3
#define CITIZEN_ROWS 5

static Rectangle step1_rect(void) {
    return (Rectangle){ 8, 224, 64, 18 };
}

static Rectangle step12_rect(void) {
    return (Rectangle){ 76, 224, 70, 18 };
}

static Rectangle clear_rect(void) {
    return (Rectangle){ 150, 224, 96, 18 };
}

static Rectangle citizen_rect(uint32_t id) {
    return (Rectangle){ 252, 64 + (float)(id - 1) * 21.0f, 216, 19 };
}

static Rectangle site_rect(uint32_t index) {
    int col = (int)(index % SITE_COLS);
    int row = (int)(index / SITE_COLS);
    return (Rectangle){ 12 + (float)col * 74.0f, 64 + (float)row * 37.0f,
                        70, 33 };
}

static void ascii_copy(char *dst, size_t cap, const char *src) {
    size_t out = 0;
    if (!cap) return;
    for (size_t i = 0; src && src[i] && out + 1 < cap;) {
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

static const char *level_text(int level) {
    switch (level) {
    case 0: return "ruhig";
    case 1: return "knapp";
    case 2: return "Hunger";
    case 3: return "Schwaeche";
    case 4: return "Sterben";
    default: return "?";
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

static int64_t site_amount(const simcore_world_t *world, uint32_t site,
                           int32_t resource) {
    int64_t value = 0;
    if (resource >= 0) {
        simcore_get_site_resource(world, site, (simcore_resource_t)resource,
                                  &value);
    }
    return value;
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
    draw_text(label, (int)rect.x + 7, (int)rect.y + 5, 7,
              hot ? (Color){ 246, 224, 174, 255 }
                  : (Color){ 218, 222, 214, 255 });
}

static void status_panel(int x, const char *label, const char *value) {
    panel((Rectangle){ x, 25, 88, 19 }, (Color){ 64, 86, 106, 255 });
    draw_text(label, x + 4, 27, 5, (Color){ 150, 170, 184, 255 });
    draw_text(value, x + 4, 33, 7, (Color){ 236, 230, 210, 255 });
}

bool host_hit_step1(Vector2 p) {
    return CheckCollisionPointRec(p, step1_rect());
}

bool host_hit_step12(Vector2 p) {
    return CheckCollisionPointRec(p, step12_rect());
}

bool host_hit_clear_work(Vector2 p) {
    return CheckCollisionPointRec(p, clear_rect());
}

bool host_hit_citizen(Vector2 p, uint32_t *out_citizen) {
    for (uint32_t id = 1; id <= CITIZEN_ROWS; ++id) {
        if (CheckCollisionPointRec(p, citizen_rect(id))) {
            if (out_citizen) *out_citizen = id;
            return true;
        }
    }
    return false;
}

bool host_hit_work(Vector2 p, uint32_t *out_site) {
    for (uint32_t i = 0; i < HOST_SITE_COUNT && i < SITE_COLS * SITE_ROWS; ++i) {
        if (CheckCollisionPointRec(p, site_rect(i))) {
            if (out_site) *out_site = HOST_SITES[i].id;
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

Vector2 host_work_center(uint32_t site_id) {
    for (uint32_t i = 0; i < HOST_SITE_COUNT && i < SITE_COLS * SITE_ROWS; ++i) {
        if (HOST_SITES[i].id == site_id) {
            Rectangle r = site_rect(i);
            return (Vector2){ r.x + r.width / 2.0f, r.y + r.height / 2.0f };
        }
    }
    return (Vector2){ 0, 0 };
}

Vector2 host_clear_center(void) {
    Rectangle r = clear_rect();
    return (Vector2){ r.x + r.width / 2.0f, r.y + r.height / 2.0f };
}

static void draw_status(const simcore_world_t *world, const char *current_hash) {
    int64_t tick = 0;
    int64_t day = 0;
    simcore_provisions_view_t provisions = { 0 };
    simcore_status_view_t status = { 0 };
    simcore_get_tick(world, &tick);
    simcore_get_day(world, &day);
    simcore_get_provisions(world, &provisions);
    simcore_get_status(world, &status);

    draw_text("WHERE WE ARE", UI_MARGIN, 3, 12,
              (Color){ 232, 226, 206, 255 });
    draw_text("M3 - UI-SCHALE AUS KERNWERTEN", UI_MARGIN, 17, 6,
              (Color){ 150, 172, 188, 255 });

    status_panel(8, "TAG / TICK",
                 TextFormat("%lld / %lld", (long long)day, (long long)tick));
    status_panel(100, "BUERGER",
                 TextFormat("%u %s", provisions.citizens,
                            status.game_over ? "beendet" : "spielt"));
    status_panel(192, "LAGE",
                 TextFormat("%s %s", level_text(provisions.level),
                            provisions.missing_milli
                                ? milli_text(-provisions.missing_milli) : ""));
    status_panel(284, "LAGER",
                 TextFormat("B%s A%s",
                            milli_text(host_total_amount(world, HOST_FOOD_RESOURCE)),
                            milli_text(host_total_amount(world, HOST_BRANCH_RESOURCE))));
    char prefix[9];
    hash_prefix(prefix, current_hash);
    status_panel(376, "HASH / TICKS", TextFormat("%s %d", prefix, (int)tick));
}

static void draw_work(const simcore_world_t *world, uint32_t selected) {
    panel((Rectangle){ 8, 48, 232, 138 }, (Color){ 72, 96, 116, 255 });
    draw_text("ARBEIT - STAETTE", 12, 52, 6,
              (Color){ 150, 170, 184, 255 });

    simcore_citizen_view_t citizen = { 0 };
    bool has_selection = selected != 0
        && simcore_get_citizen(world, selected - 1, &citizen) == SIMCORE_OK;
    if (has_selection) {
        char work_text[32];
        if (citizen.workplace) {
            snprintf(work_text, sizeof(work_text), "#%u", citizen.workplace);
        } else {
            snprintf(work_text, sizeof(work_text), "ohne");
        }
        draw_text(TextFormat("P%u -> %s", citizen.id, work_text),
                  126, 52, 6, (Color){ 246, 224, 174, 255 });
    } else {
        draw_text("erst P waehlen", 126, 52, 6,
                  (Color){ 170, 184, 188, 255 });
    }

    for (uint32_t i = 0; i < HOST_SITE_COUNT && i < SITE_COLS * SITE_ROWS; ++i) {
        const host_site_def_t *site = &HOST_SITES[i];
        Rectangle r = site_rect(i);
        bool chosen = has_selection && citizen.workplace == site->id;
        DrawRectangleRec(r, chosen ? (Color){ 54, 70, 82, 255 }
                                   : (Color){ 21, 28, 37, 255 });
        DrawRectangleLinesEx(r, 1, chosen ? (Color){ 210, 184, 112, 255 }
                                          : (Color){ 58, 78, 96, 255 });
        draw_text(TextFormat("#%u %s", site->id, site_label(site->type_key)),
                  (int)r.x + 4, (int)r.y + 3, 6,
                  chosen ? (Color){ 246, 224, 174, 255 }
                         : (Color){ 220, 214, 196, 255 });
        if (site->primary_resource >= 0) {
            draw_text(TextFormat("%s %s",
                                 resource_label(site->primary_resource),
                                 milli_text(site_amount(world, site->id,
                                                        site->primary_resource))),
                      (int)r.x + 4, (int)r.y + 16, 5,
                      (Color){ 170, 184, 188, 255 });
        } else {
            draw_text("leer", (int)r.x + 4, (int)r.y + 16, 5,
                      (Color){ 146, 166, 172, 255 });
        }
    }
    draw_text("Klick weist P zu; Kern prueft", 12, 174, 5,
              (Color){ 146, 166, 172, 255 });
}

static void draw_selection(const simcore_world_t *world, uint32_t selected) {
    panel((Rectangle){ 248, 48, 224, 138 }, (Color){ 72, 96, 116, 255 });
    draw_text("AUSWAHL", 252, 52, 6, (Color){ 150, 170, 184, 255 });

    uint32_t citizens = 0;
    simcore_get_citizen_count(world, &citizens);
    for (uint32_t id = 1; id <= citizens && id <= CITIZEN_ROWS; ++id) {
        simcore_citizen_view_t c = { 0 };
        if (simcore_get_citizen(world, id - 1, &c) != SIMCORE_OK) continue;
        bool chosen = c.id == selected;
        Rectangle row = citizen_rect(id);
        DrawRectangleRec(row, chosen ? (Color){ 43, 52, 66, 255 }
                                     : (Color){ 21, 28, 37, 255 });
        DrawRectangleLinesEx(row, 1,
                             chosen ? (Color){ 210, 184, 112, 255 }
                                    : (Color){ 58, 78, 96, 255 });
        draw_text(TextFormat("P%u %s", c.id, action_text(c.action)),
                  (int)row.x + 4, (int)row.y + 1, 6,
                  chosen ? (Color){ 246, 224, 174, 255 }
                         : (Color){ 226, 220, 200, 255 });
        draw_text(TextFormat("H%d R%d  A#%u Z%u", c.hunger, c.rest,
                             c.workplace, c.work_cycles),
                  (int)row.x + 4, (int)row.y + 9, 5,
                  (Color){ 170, 184, 188, 255 });
    }

    simcore_citizen_view_t chosen = { 0 };
    if (selected != 0
        && simcore_get_citizen(world, selected - 1, &chosen) == SIMCORE_OK) {
        char recipe_text[16];
        if (chosen.work_recipe) {
            snprintf(recipe_text, sizeof(recipe_text), "#%u", chosen.work_recipe);
        } else {
            snprintf(recipe_text, sizeof(recipe_text), "Rohstoff");
        }
        draw_text(TextFormat("Arbeit #%u  Rezept %s", chosen.workplace,
                             recipe_text),
                  252, 170, 5, (Color){ 218, 214, 196, 255 });
        draw_text(TextFormat("Zyklen %u  Fortschritt %d", chosen.work_cycles,
                             chosen.work_progress),
                  252, 178, 5, (Color){ 170, 184, 188, 255 });
    } else {
        draw_text("keine Auswahl - P anklicken", 252, 174, 5,
                  (Color){ 170, 184, 188, 255 });
    }
}

void host_draw_scene(simcore_world_t *world, int ticks_done, uint32_t selected,
                     const char *start_hash, const char *current_hash,
                     const char *notice, host_layout_t layout) {
    (void)ticks_done;
    ClearBackground((Color){ 16, 20, 28, 255 });
    draw_status(world, current_hash);
    draw_work(world, selected);
    draw_selection(world, selected);
    host_draw_events(world);

    button(step1_rect(), "+1 Tick", false);
    button(step12_rect(), "+12 Ticks", false);
    button(clear_rect(), "OHNE ARBEIT", false);
    if (notice && notice[0]) {
        draw_text(notice, 252, 229, 6, (Color){ 218, 214, 196, 255 });
    }

    char start_prefix[9], now_prefix[9];
    hash_prefix(start_prefix, start_hash);
    hash_prefix(now_prefix, current_hash);
    draw_text(TextFormat("START %s  JETZT %s", start_prefix, now_prefix),
              8, 248, 6, (Color){ 140, 160, 170, 255 });
    draw_text("Maus: P / Staette / Arbeit   LEER +1   RECHTS +12   1-5 waehlen",
              8, 258, 5, (Color){ 124, 146, 160, 255 });
    draw_text(TextFormat("SKALA %dx", layout.scale), 424, 258, 6,
              (Color){ 140, 160, 170, 255 });
}
