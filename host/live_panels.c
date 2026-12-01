/* M5.4: Panels für Ereignisse und Rezepte. Werte kommen aus simcore_*;
   die Rezeptwahl sendet einen echten Command und zeigt den Kernfehler. */
#include "live_panels.h"
#include "host_input.h"
#include "font.h"
#include "ui_shared.h"

#include <stdio.h>

#define PANEL_X 6.0f
#define PANEL_Y 48.0f
#define PANEL_W 176.0f
#define PANEL_H 188.0f
#define ROW_H 18.0f
#define LIST_Y 62.0f

static void set_notice(host_live_actions_t *state, bool ok, const char *text) {
    snprintf(state->notice, sizeof(state->notice), "%s", text);
    state->notice_ok = ok;
}

static void toggle(host_live_actions_t *state, int32_t panel) {
    state->panel = state->panel == panel ? 0 : panel;
    state->recipe_index = 0;
}

static uint32_t recipe_count(const simcore_world_t *world) {
    uint32_t count = 0;
    if (simcore_get_recipe_count(world, &count) != SIMCORE_OK) return 0;
    return count;
}

static bool recipe_id(const simcore_world_t *world, int32_t index,
                      uint32_t *out) {
    uint32_t count = recipe_count(world);
    if (index < 0 || (uint32_t)index >= count) return false;
    return simcore_get_recipe_id(world, (uint32_t)index, out) == SIMCORE_OK;
}

static void assign_recipe(host_live_actions_t *state, simcore_world_t *world) {
    if (state->panel != 2) return;
    if (state->selection.kind != HOST_SELECT_CITIZEN) {
        set_notice(state, false, "Erst eine Person waehlen");
        return;
    }
    uint32_t id = 0;
    if (!recipe_id(world, state->recipe_index, &id)) {
        set_notice(state, false, "Kein Rezept gewaehlt");
        return;
    }
    simcore_command_t_payload command = {
        SIMCORE_CMD_ASSIGN_RECIPE, state->selection.id, id, 0, 0
    };
    simcore_result_t status = simcore_dispatch(world, &command);
    state->last_status = status;
    if (status == SIMCORE_OK) {
        snprintf(state->notice, sizeof(state->notice),
                 "Person %u: Rezept #%u", state->selection.id, id);
        state->notice_ok = true;
        return;
    }
    if (status == SIMCORE_ERR_RECIPE_LOCKED) {
        set_notice(state, false, "Kern: Rezept gesperrt");
    } else if (status == SIMCORE_ERR_RECIPE_SITE) {
        set_notice(state, false, "Kern: kein Rezeptort");
    } else if (status == SIMCORE_ERR_TOOL_MISSING) {
        set_notice(state, false, "Kern: Werkzeug fehlt");
    } else if (status == SIMCORE_ERR_INSUFFICIENT_RESOURCE) {
        set_notice(state, false, "Kern: Material fehlt");
    } else if (status == SIMCORE_ERR_RECIPE_NOT_FOUND) {
        set_notice(state, false, "Kern: Rezept nicht gefunden");
    } else if (status == SIMCORE_ERR_CITIZEN_NOT_FOUND) {
        set_notice(state, false, "Kern: Person nicht gefunden");
    } else {
        set_notice(state, false, "Kern: Rezept abgelehnt");
    }
}

bool host_live_panels_key(host_live_actions_t *state, simcore_world_t *world) {
    if (!state) return false;
    if (host_input_key(KEY_E)) {
        toggle(state, 1);
        return true;
    }
    if (host_input_key(KEY_R)) {
        toggle(state, 2);
        return true;
    }
    if (state->panel == 0) return false;
    if (host_input_key(KEY_ESCAPE)) {
        state->panel = 0;
        return true;
    }
    if (state->panel == 2) {
        uint32_t count = recipe_count(world);
        if (count > 0 && host_input_key(KEY_UP)) {
            state->recipe_index = (state->recipe_index + (int32_t)count - 1)
                % (int32_t)count;
        }
        if (count > 0 && host_input_key(KEY_DOWN)) {
            state->recipe_index = (state->recipe_index + 1) % (int32_t)count;
        }
        if (host_input_key(KEY_ENTER)) host_live_panels_activate(state, world);
    }
    return true;
}

bool host_live_panels_activate(host_live_actions_t *state,
                               simcore_world_t *world) {
    if (!state || !world) return false;
    assign_recipe(state, world);
    return state->last_status == SIMCORE_OK;
}

bool host_live_panels_click(host_live_actions_t *state, simcore_world_t *world,
                            Vector2 point) {
    if (!state || state->panel == 0) return false;
    Rectangle rect = { PANEL_X, PANEL_Y, PANEL_W, PANEL_H };
    if (point.x < rect.x || point.x >= rect.x + rect.width
        || point.y < rect.y || point.y >= rect.y + rect.height) {
        return false;
    }
    if (state->panel == 2) {
        uint32_t count = recipe_count(world);
        int32_t row = (int32_t)((point.y - LIST_Y) / ROW_H);
        if (row >= 0 && (uint32_t)row < count) state->recipe_index = row;
    }
    return true;
}

static void draw_events(const simcore_world_t *world) {
    uint32_t count = 0;
    simcore_get_event_count(world, &count);
    label("live.events.title", "EREIGNISSE", PANEL_X + 4, PANEL_Y + 4,
          PANEL_W - 8, 8, C_MUTED);
    if (count == 0) {
        label("live.events.empty", "keine Ereignisse", PANEL_X + 4,
              LIST_Y, PANEL_W - 8, 8, C_DIM);
        return;
    }
    uint32_t first = count > 5 ? count - 5 : 0;
    for (uint32_t i = first; i < count; ++i) {
        simcore_event_view_t event = { 0 };
        if (simcore_get_event(world, i, &event) != SIMCORE_OK) continue;
        char line[64];
        snprintf(line, sizeof(line), "Tick %lld · Art %d",
                 (long long)event.tick, event.kind);
        label("live.events.row", line, PANEL_X + 4,
              LIST_Y + (float)(i - first) * 15.0f, PANEL_W - 8, 8, C_TEXT);
    }
}

static void draw_recipes(const simcore_world_t *world,
                         const host_live_actions_t *state) {
    uint32_t count = recipe_count(world);
    label("live.recipes.title", "REZEPTE", PANEL_X + 4, PANEL_Y + 4,
          PANEL_W - 8, 8, C_MUTED);
    for (uint32_t i = 0; i < count && i < 6; ++i) {
        uint32_t id = 0;
        simcore_recipe_view_t recipe = { 0 };
        if (simcore_get_recipe_id(world, i, &id) != SIMCORE_OK) continue;
        if (simcore_get_recipe(world, id, &recipe) != SIMCORE_OK) continue;
        char line[64];
        snprintf(line, sizeof(line), "#%u %s · F%d", id,
                 recipe.unlocked ? "frei" : "gesperrt", recipe.ability);
        Color color = (int32_t)i == state->recipe_index ? C_GOLD : C_TEXT;
        label("live.recipes.row", line, PANEL_X + 4,
              LIST_Y + (float)i * ROW_H, PANEL_W - 8, 8, color);
        if ((int32_t)i == state->recipe_index) {
            DrawRectangleLines((int)PANEL_X + 2, (int)(LIST_Y + (float)i * ROW_H) - 2,
                               (int)PANEL_W - 4, (int)ROW_H,
                               (Color){ 232, 196, 108, 255 });
        }
    }
    label("live.recipes.hint", "Hoch/Runter · Enter", PANEL_X + 4,
          PANEL_Y + PANEL_H - 16, PANEL_W - 8, 8, C_DIM);
}

void host_live_panels_draw(const host_world_view_t *view,
                           const simcore_world_t *world,
                           const host_live_actions_t *state) {
    if (!view || !world || !state || state->panel == 0
        || !host_font_ready()) return;
    panel("live.panel", (Rectangle){ PANEL_X, PANEL_Y, PANEL_W, PANEL_H });
    if (state->panel == 1) draw_events(world);
    else draw_recipes(world, state);
}
