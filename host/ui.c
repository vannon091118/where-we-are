/* M3.2-Auswahl-UI: Status, Lage, Inspektor und Werkzeugleiste.
   Alle fachlichen Werte kommen aus simcore_*; diese Datei zeichnet nur. */
#include "raylib.h"
#include "simcore.h"
#include "actions.h"
#include "generated_content.h"
#include "font.h"
#include "selection.h"
#include "ui_shared.h"
#include "ui_dump.h"
#include "ui_build.h"
#include "ui_inspector.h"
#include "ui_chrome.h"
#include "ui_m34.h"
#include "view.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define VIEW_W 480
#define VIEW_H 270
#define MARGIN 8

static const Color C_BG = { 14, 18, 25, 255 };
static const Color C_PANEL = { 25, 32, 43, 255 };
const Color C_CARD = { 20, 27, 37, 255 };
const Color C_LINE = { 67, 88, 106, 255 };
const Color C_TEXT = { 232, 226, 208, 255 };
const Color C_MUTED = { 145, 166, 181, 255 };
const Color C_GOLD = { 224, 194, 119, 255 };
const Color C_DIM = { 88, 105, 116, 255 };

const char *type_label(const char *key) {
    if (strcmp(key, "store_tent") == 0) return "Lager";
    if (strcmp(key, "tree") == 0) return "Baum";
    if (strcmp(key, "stone_scatter") == 0) return "Stein";
    if (strcmp(key, "bush") == 0) return "Staude";
    if (strcmp(key, "ore_node") == 0) return "Erz";
    if (strcmp(key, "coal_node") == 0) return "Kohle";
    if (strcmp(key, "clear_ground") == 0) return "Boden";
    if (strcmp(key, "firepit") == 0) return "Feuer";
    if (strcmp(key, "field") == 0) return "Feld";
    if (strcmp(key, "forge") == 0) return "Schmiede";
    if (strcmp(key, "engineering_shop") == 0) return "Werkstatt";
    return key;
}

const char *resource_label(int32_t id) {
    switch (id) {
    case 0: return "Ast";
    case 1: return "Holz";
    case 2: return "Stein";
    case 3: return "Feuerstein";
    case 4: return "Beeren";
    case 5: return "Fasern";
    case 6: return "Getreide";
    case 7: return "Eisenerz";
    case 8: return "Kohle";
    case 14: return "Steinaxt";
    default: return "Rohstoff";
    }
}

const char *room_label(int32_t type) {
    switch (type) {
    case SIMCORE_ROOM_HOUSE: return "Wohnraum";
    case SIMCORE_ROOM_FIELD: return "Acker";
    case SIMCORE_ROOM_WORKSHOP: return "Werkstatt";
    case SIMCORE_ROOM_STORAGE: return "Lager";
    case SIMCORE_ROOM_ROAD: return "Weg";
    default: return "Raum";
    }
}

const char *action_label(int32_t action) {
    switch (action) {
    case SIMCORE_CITIZEN_WORK: return "Arbeit";
    case SIMCORE_CITIZEN_TO_FOOD: return "Weg zum Essen";
    case SIMCORE_CITIZEN_EATING: return "Mahlzeit";
    case SIMCORE_CITIZEN_BLOCKED: return "blockiert";
    case SIMCORE_CITIZEN_TO_REST: return "Weg zur Ruhe";
    case SIMCORE_CITIZEN_RESTING: return "Ruhe";
    default: return "unbekannt";
    }
}

static const char *action_short(int32_t action) {
    switch (action) {
    case SIMCORE_CITIZEN_WORK: return "Arbeit";
    case SIMCORE_CITIZEN_TO_FOOD: return "Essen";
    case SIMCORE_CITIZEN_EATING: return "isst";
    case SIMCORE_CITIZEN_BLOCKED: return "block.";
    case SIMCORE_CITIZEN_TO_REST: return "Ruhe";
    case SIMCORE_CITIZEN_RESTING: return "Ruhe";
    default: return "?";
    }
}

const char *milli_text(int64_t value) {
    static char buffers[10][32];
    static int slot;
    char *buf = buffers[slot];
    slot = (slot + 1) % 10;
    bool neg = value < 0;
    uint64_t v = neg ? (uint64_t)(-value) : (uint64_t)value;
    snprintf(buf, 32, "%s%llu,%01llu", neg ? "-" : "",
             (unsigned long long)(v / 1000),
             (unsigned long long)((v % 1000) / 100));
    return buf;
}

void panel(const char *id, Rectangle r) {
    DrawRectangleRec(r, C_PANEL);
    DrawRectangleLinesEx(r, 1, C_LINE);
    host_ui_dump_add(id, "panel", r, "", 0, false, false, "", false, r);
}

void label(const char *id, const char *text, float x, float y,
                  float width, int size, Color color) {
    float height = (float)size + 2.0f;
    Rectangle r = { x, y, width, height };
    host_font_draw(text, x, y, size, color);
    host_ui_dump_add(id, "text", r, text, size, false, false, "", false, r);
}

static void draw_status(const simcore_world_t *world, const char *sequence,
                        host_ui_mode_t mode,
                        const host_action_state_t *actions) {
    int64_t tick = 0;
    int64_t day = 0;
    uint32_t citizens = 0;
    simcore_provisions_view_t provisions = { 0 };
    simcore_get_tick(world, &tick);
    simcore_get_day(world, &day);
    simcore_get_citizen_count(world, &citizens);
    simcore_get_provisions(world, &provisions);

    panel("status.bar", (Rectangle){ 0, 0, VIEW_W, 36 });
    label("status.title", "WHERE WE ARE", 8, 4, 100, 16, C_TEXT);
    label("status.subtitle", mode == HOST_UI_M3_3
          ? "M3.3 · WERKZEUG" : "M3.2 · AUSWAHL",
          8, 23, 100, 8, C_MUTED);
    label("status.tick", TextFormat("TAG %lld · %lld",
          (long long)day, (long long)tick), 116, 5, 80, 8, C_MUTED);
    label("status.citizens", TextFormat("BÜRGER %u", citizens),
          116, 16, 80, 16, C_TEXT);
    label("status.store.label", "LAGER", 200, 5, 80, 8, C_MUTED);
    label("status.store", milli_text(host_total_amount(world, HOST_FOOD_RESOURCE)),
          200, 16, 80, 16, C_TEXT);
    const char *level = provisions.level == 0 ? "ruhig" :
                        provisions.level == 1 ? "knapp" :
                        provisions.level == 2 ? "Hunger" :
                        provisions.level == 3 ? "Schwäche" : "Sterben";
    label("status.level.label", "LAGE", 284, 5, 80, 8, C_MUTED);
    label("status.level", level, 284, 16, 80, 16, C_TEXT);
    label("status.sequence", sequence ? sequence : "S0",
          368, 5, 80, 8, C_MUTED);
    const char *phase = "AUSWAHL/LAGE";
    if (mode == HOST_UI_M3_3) {
        phase = actions && actions->tool == HOST_TOOL_WORK ? "ARBEIT"
              : actions && actions->tool == HOST_TOOL_BUILD ? "BAUEN"
              : "BEREIT";
    }
    label("status.phase", phase, 368, 16, 90, 16, C_TEXT);
}

static void draw_world(const simcore_world_t *world,
                       const host_selection_t *selection,
                       host_ui_mode_t mode) {
    panel("world.panel", (Rectangle){ 8, 40, 300, 168 });
    label("world.title", "WELT · LAGE", 12, 44, 120, 8, C_MUTED);
    uint32_t sites = 0;
    uint32_t citizens = 0;
    uint32_t rooms = 0;
    simcore_get_site_count(world, &sites);
    simcore_get_citizen_count(world, &citizens);
    simcore_get_room_count(world, &rooms);
    label("world.count", TextFormat("%u STÄTTEN · %u P · %u RAUM",
          sites, citizens, rooms), 138, 44, 166, 8, C_MUTED);

    for (uint32_t i = 0; i < HOST_SITE_COUNT && i < 9; ++i) {
        const host_site_def_t *site = &HOST_SITES[i];
        uint32_t type = 0;
        int32_t sx = 0, sy = 0;
        simcore_get_site_info(world, site->id, &type, &sx, &sy);
        (void)type;
        int col = (int)(i % 3);
        int row = (int)(i / 3);
        Rectangle r = { 12.0f + (float)col * 96.0f,
                        52.0f + (float)row * 36.0f, 90, 34 };
        bool selected = selection->kind == HOST_SELECT_SITE
            && selection->id == site->id;
        char id[32];
        snprintf(id, sizeof(id), "world.site.%u", site->id);
        host_ui_object_card(id, r, "site", site->id, selected);
        snprintf(id, sizeof(id), "world.site.%u.name", site->id);
        label(id, TextFormat("#%u %s", site->id, type_label(site->type_key)),
              r.x + 3, r.y + 2, r.width - 6, 8, C_TEXT);
        snprintf(id, sizeof(id), "world.site.%u.stock", site->id);
        if (site->primary_resource >= 0) {
            int64_t amount = 0;
            simcore_get_site_resource(world, site->id,
                                      (simcore_resource_t)site->primary_resource,
                                      &amount);
            label(id, TextFormat("%s %s", resource_label(site->primary_resource),
                                 milli_text(amount)),
                  r.x + 3, r.y + 11, r.width - 6, 8, C_MUTED);
        } else {
            label(id, "kein Vorrat", r.x + 3, r.y + 11, r.width - 6, 8, C_MUTED);
        }
        if (selected) {
            snprintf(id, sizeof(id), "world.site.%u.cause", site->id);
            bool work = site->type == SIMCORE_SITE_TREE
                || site->type == SIMCORE_SITE_BUSH
                || site->type == SIMCORE_SITE_STONE_SCATTER
                || site->type == SIMCORE_SITE_ORE_NODE
                || site->type == SIMCORE_SITE_COAL_NODE;
            const char *cause = work ? "kein Arbeiter" : "kein Platz";
            for (uint32_t c = 0; c < citizens; ++c) {
                simcore_citizen_view_t view = { 0 };
                simcore_get_citizen(world, c, &view);
                if (view.workplace == site->id) {
                    cause = view.work_recipe ? "Rezeptarbeit" : "Arbeit läuft";
                    break;
                }
            }
            host_ui_cause_label(id, cause, r);
        } else {
            snprintf(id, sizeof(id), "world.site.%u.pos", site->id);
            label(id, TextFormat("Feld %d,%d", sx, sy),
                  r.x + 3, r.y + 23, r.width - 6, 8, C_DIM);
        }
    }

    if (mode == HOST_UI_M3_3) host_ui_draw_build_spot(world, selection);

    for (uint32_t i = 0; i < citizens && i < 5; ++i) {
        simcore_citizen_view_t view = { 0 };
        if (simcore_get_citizen(world, i, &view) != SIMCORE_OK) continue;
        Rectangle r = { 12.0f + (float)i * 55.0f, 162, 52, 20 };
        bool selected = selection->kind == HOST_SELECT_CITIZEN
            && selection->id == view.id;
        char id[32];
        snprintf(id, sizeof(id), "world.person.%u", view.id);
        host_ui_object_card(id, r, "person", view.id, selected);
        snprintf(id, sizeof(id), "world.person.%u.name", view.id);
        label(id, TextFormat("P%u", view.id), r.x + 3, r.y,
              r.width - 6, 8, C_TEXT);
        if (selected) {
            const char *cause = view.workplace ? "Arbeit" : "ohne";
            if (view.action == SIMCORE_CITIZEN_EATING) cause = "isst";
            else if (view.action == SIMCORE_CITIZEN_TO_FOOD) cause = "Essen";
            else if (view.action == SIMCORE_CITIZEN_BLOCKED) cause = "block.";
            else if (view.action == SIMCORE_CITIZEN_RESTING
                     || view.action == SIMCORE_CITIZEN_TO_REST) cause = "ruht";
            snprintf(id, sizeof(id), "world.person.%u.cause", view.id);
            host_ui_cause_label(id, cause, r);
        } else {
            snprintf(id, sizeof(id), "world.person.%u.action", view.id);
            label(id, action_short(view.action), r.x + 3, r.y + 11,
                  r.width - 6, 8, C_MUTED);
        }
    }

    for (uint32_t i = 0; i < rooms && i < 3; ++i) {
        simcore_room_view_t room = { 0 };
        if (simcore_get_room(world, i, &room) != SIMCORE_OK) continue;
        Rectangle r = { 12.0f + (float)i * 96.0f, 185, 88, 20 };
        bool selected = selection->kind == HOST_SELECT_ROOM
            && selection->id == room.id;
        char id[32];
        snprintf(id, sizeof(id), "world.room.%u", room.id);
        host_ui_object_card(id, r, "room", room.id, selected);
        snprintf(id, sizeof(id), "world.room.%u.name", room.id);
        label(id, TextFormat("Raum %u · %s", room.id, room_label(room.type)),
              r.x + 3, r.y, r.width - 6, 8, C_TEXT);
        snprintf(id, sizeof(id), "world.room.%u.status", room.id);
        if (selected) {
            snprintf(id, sizeof(id), "world.room.%u.cause", room.id);
            host_ui_cause_label(id, "gebaut/frei", r);
        } else {
            label(id, "gebaut", r.x + 3, r.y + 11, r.width - 6, 8, C_MUTED);
        }
    }
}

bool citizen_view(const simcore_world_t *world, uint32_t id,
                         simcore_citizen_view_t *out, uint32_t *out_index) {
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) return false;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_citizen_view_t view = { 0 };
        if (simcore_get_citizen(world, i, &view) != SIMCORE_OK) continue;
        if (view.id == id) {
            if (out) *out = view;
            if (out_index) *out_index = i;
            return true;
        }
    }
    return false;
}

const host_site_def_t *site_def(uint32_t id) {
    for (uint32_t i = 0; i < HOST_SITE_COUNT; ++i) {
        if (HOST_SITES[i].id == id) return &HOST_SITES[i];
    }
    return NULL;
}

bool site_is_workplace(const host_site_def_t *site) {
    if (!site) return false;
    return site->type == SIMCORE_SITE_TREE
        || site->type == SIMCORE_SITE_BUSH
        || site->type == SIMCORE_SITE_STONE_SCATTER
        || site->type == SIMCORE_SITE_ORE_NODE
        || site->type == SIMCORE_SITE_COAL_NODE;
}

bool worker_for_site(const simcore_world_t *world, uint32_t site_id,
                            simcore_citizen_view_t *out) {
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) return false;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_citizen_view_t view = { 0 };
        if (simcore_get_citizen(world, i, &view) != SIMCORE_OK) continue;
        if (view.workplace == site_id) {
            if (out) *out = view;
            return true;
        }
    }
    return false;
}

void host_draw_scene_mode(simcore_world_t *world, int ticks_done,
                          const host_selection_t *selection,
                          const char *start_hash, const char *current_hash,
                          const char *notice, host_layout_t layout,
                          const host_click_trace_t *click,
                          const char *sequence, host_ui_mode_t mode,
                          const host_action_state_t *actions) {
    if (mode == HOST_UI_M3_4) { host_draw_scene_m34(world, ticks_done, selection, start_hash, current_hash, notice, layout, click, sequence); return; }
    (void)ticks_done;
    (void)notice;
    host_ui_dump_reset();
    host_ui_dump_set_context(mode == HOST_UI_M3_3 ? "M3.3" : "M3.2",
                             sequence, selection, click);
    if (mode == HOST_UI_M3_3) host_ui_dump_set_action(actions);
    const host_selection_t none = { HOST_SELECT_NONE, 0 };
    if (!selection) selection = &none;
    ClearBackground(C_BG);
    draw_status(world, sequence, mode, actions);
    draw_world(world, selection, mode);
    host_ui_draw_inspector_mode(world, selection, mode, actions);
    host_ui_draw_toolbar(selection, mode, actions,
                         host_build_spot_present(world));
    const char *footer_hash = mode == HOST_UI_M3_3 && start_hash
        ? start_hash : current_hash;
    host_ui_draw_footer(world, footer_hash, layout, sequence, mode);
}

void host_draw_scene(simcore_world_t *world, int ticks_done,
                     const host_selection_t *selection,
                     const char *start_hash, const char *current_hash,
                     const char *notice, host_layout_t layout,
                     const host_click_trace_t *click,
                     const char *sequence) {
    host_draw_scene_mode(world, ticks_done, selection, start_hash,
                         current_hash, notice, layout, click, sequence,
                         HOST_UI_M3_2, NULL);
}
