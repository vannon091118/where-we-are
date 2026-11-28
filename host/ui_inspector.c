/* M3.2-Inspektor für Person, Site und Raum.
   Die Werte kommen aus simcore_*; diese Datei zeichnet nur. */
#include "ui_shared.h"
#include "ui_inspector.h"

#include <stdio.h>

static void draw_inspector_person(const simcore_world_t *world,
                                  uint32_t id) {
    simcore_citizen_view_t c = { 0 };
    if (!citizen_view(world, id, &c, NULL)) return;
    const host_site_def_t *site = site_def(c.workplace);
    const char *role = c.workplace == 0 ? "ohne Arbeit" :
        (c.work_recipe ? "Rezeptarbeit" : "Sammler");
    char cause[96];
    if (c.action == SIMCORE_CITIZEN_EATING) snprintf(cause, sizeof(cause), "Mahlzeit läuft");
    else if (c.action == SIMCORE_CITIZEN_TO_FOOD) snprintf(cause, sizeof(cause), "geht zur Mahlzeit");
    else if (c.action == SIMCORE_CITIZEN_BLOCKED) snprintf(cause, sizeof(cause), "blockiert: kein Vorrat");
    else if (c.action == SIMCORE_CITIZEN_RESTING
             || c.action == SIMCORE_CITIZEN_TO_REST) snprintf(cause, sizeof(cause), "ruht sich aus");
    else if (c.workplace == 0) snprintf(cause, sizeof(cause), "ohne Arbeitsplatz");
    else snprintf(cause, sizeof(cause), "arbeitet · Zyklus %d/100", c.work_progress);

    label("inspector.name", TextFormat("PERSON %u", c.id), 316, 54, 150, 16, C_TEXT);
    label("inspector.role", TextFormat("Rolle: %s", role), 316, 74, 150, 8, C_MUTED);
    label("inspector.hunger.label", "HUNGER / 1000", 316, 86, 150, 8, C_MUTED);
    label("inspector.hunger", TextFormat("%d", c.hunger), 316, 96, 150, 16, C_TEXT);
    label("inspector.task", TextFormat("Aufgabe: %s", action_label(c.action)),
          316, 116, 150, 8, C_TEXT);
    label("inspector.site", site
          ? TextFormat("Site: #%u %s", site->id, type_label(site->type_key))
          : "Site: keine", 316, 128, 150, 8, C_MUTED);
    label("inspector.recipe", TextFormat("Rezept: %s · %d/100",
          c.work_recipe ? "gesetzt" : "frei", c.work_progress),
          316, 140, 150, 8, C_MUTED);
    label("inspector.cycles", TextFormat("Zyklen: %u · Rest %d",
          c.work_cycles, c.rest), 316, 152, 150, 8, C_MUTED);
    label("inspector.cause.label", "URSACHE", 316, 164, 150, 8, C_MUTED);
    label("inspector.cause", cause, 316, 176, 150, 8, C_GOLD);
}

static void draw_inspector_site(const simcore_world_t *world, uint32_t id) {
    const host_site_def_t *site = site_def(id);
    if (!site) return;
    uint32_t type = 0;
    int32_t sx = 0, sy = 0;
    simcore_get_site_info(world, id, &type, &sx, &sy);
    (void)type;
    bool work = site_is_workplace(site);
    simcore_citizen_view_t worker = { 0 };
    bool has_worker = worker_for_site(world, id, &worker);
    int64_t stock = 0;
    if (site->primary_resource >= 0) {
        simcore_get_site_resource(world, id,
                                  (simcore_resource_t)site->primary_resource,
                                  &stock);
    }
    char cause[96];
    if (!work) snprintf(cause, sizeof(cause), "kein Arbeitsplatz");
    else if (!has_worker) snprintf(cause, sizeof(cause), "kein Arbeiter");
    else if (stock <= 0) snprintf(cause, sizeof(cause), "Vorrat leer");
    else if (worker.work_recipe != 0) snprintf(cause, sizeof(cause),
        "Person %u · Rezept %d/100", worker.id, worker.work_progress);
    else snprintf(cause, sizeof(cause), "Person %u · Zyklus %d/100",
                  worker.id, worker.work_progress);

    label("inspector.name", TextFormat("SITE %u", id), 316, 54, 150, 16, C_TEXT);
    label("inspector.role", TextFormat("%s · %s", type_label(site->type_key),
          work ? "Arbeitsplatz" : "kein Arbeitsplatz"), 316, 74, 150, 8, C_MUTED);
    label("inspector.stock.label", "VORRAT", 316, 86, 150, 8, C_MUTED);
    if (site->primary_resource >= 0) {
        label("inspector.stock", TextFormat("%s %s",
              resource_label(site->primary_resource), milli_text(stock)),
              316, 96, 150, 16, C_TEXT);
    } else {
        label("inspector.stock", "kein Vorrat", 316, 96, 150, 16, C_TEXT);
    }
    label("inspector.task", has_worker
          ? TextFormat("Arbeiter: Person %u", worker.id)
          : "Arbeiter: keiner", 316, 116, 150, 8, C_TEXT);
    label("inspector.recipe", has_worker
          ? TextFormat("Rezept: %s · %d/100",
                       worker.work_recipe ? "gesetzt" : "frei",
                       worker.work_progress)
          : "Rezept: —", 316, 128, 150, 8, C_MUTED);
    label("inspector.position", TextFormat("Lage: Feld %d,%d", sx, sy),
          316, 140, 150, 8, C_MUTED);
    label("inspector.cause.label", "URSACHE", 316, 164, 150, 8, C_MUTED);
    label("inspector.cause", cause, 316, 176, 150, 8, C_GOLD);
}

static void draw_inspector_room(const simcore_world_t *world, uint32_t id) {
    uint32_t count = 0;
    simcore_get_room_count(world, &count);
    simcore_room_view_t room = { 0 };
    bool found = false;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_room_view_t candidate = { 0 };
        if (simcore_get_room(world, i, &candidate) != SIMCORE_OK) continue;
        if (candidate.id == id) {
            room = candidate;
            found = true;
            break;
        }
    }
    if (!found) return;
    simcore_room_type_view_t type = { 0 };
    simcore_get_room_type(room.type, &type);
    label("inspector.name", TextFormat("RAUM %u", room.id),
          316, 54, 150, 16, C_TEXT);
    label("inspector.role", TextFormat("%s · gebaut", room_label(room.type)),
          316, 74, 150, 8, C_MUTED);
    label("inspector.status.label", "STATUS", 316, 86, 150, 8, C_MUTED);
    label("inspector.status", "gebaut", 316, 96, 150, 16, C_TEXT);
    label("inspector.position", TextFormat("Lage: Feld %d,%d · %d×%d",
          room.col, room.row, room.width, room.height),
          316, 116, 150, 8, C_TEXT);
    label("inspector.cost", TextFormat("Kosten: %d Ast · %d Stein",
          type.cost_branch, type.cost_stone), 316, 128, 150, 8, C_MUTED);
    label("inspector.size", TextFormat("Fläche: %d×%d", room.width, room.height),
          316, 140, 150, 8, C_MUTED);
    label("inspector.cause.label", "URSACHE", 316, 164, 150, 8, C_MUTED);
    label("inspector.cause", "gebaut · frei · 1×1",
          316, 176, 150, 8, C_GOLD);
}

static void draw_inspector_build(const simcore_world_t *world) {
    simcore_room_type_view_t type = { 0 };
    simcore_get_room_type(SIMCORE_ROOM_ROAD, &type);
    int32_t branch = 0, stone = 0;
    simcore_result_t status = simcore_plan_room(
        world, SIMCORE_ROOM_ROAD, HOST_BUILD_SPOT_COL,
        HOST_BUILD_SPOT_ROW, &branch, &stone);
    const char *cause = "baubar";
    if (status == SIMCORE_ERR_INSUFFICIENT_RESOURCE) cause = "Material fehlt";
    else if (status == SIMCORE_ERR_ROOM_BLOCKED) cause = "Feld belegt";
    else if (status != SIMCORE_OK) cause = "Bau abgelehnt";
    label("inspector.name", "BAUPLATZ", 316, 54, 150, 16, C_TEXT);
    label("inspector.role", TextFormat("Weg · Feld %d,%d",
          HOST_BUILD_SPOT_COL, HOST_BUILD_SPOT_ROW),
          316, 74, 150, 8, C_MUTED);
    label("inspector.status.label", "STATUS", 316, 86, 150, 8, C_MUTED);
    label("inspector.status", status == SIMCORE_OK ? "baubar" : "gesperrt",
          316, 96, 150, 16, C_TEXT);
    label("inspector.position", TextFormat("Lage: Feld %d,%d · %d×%d",
          HOST_BUILD_SPOT_COL, HOST_BUILD_SPOT_ROW, type.width, type.height),
          316, 116, 150, 8, C_TEXT);
    label("inspector.cost", TextFormat("Kosten: %d Ast · %d Stein",
          type.cost_branch, type.cost_stone), 316, 128, 150, 8, C_MUTED);
    label("inspector.size", TextFormat("Fläche: %d×%d",
          type.width, type.height), 316, 140, 150, 8, C_MUTED);
    label("inspector.cause.label", "URSACHE", 316, 164, 150, 8, C_MUTED);
    label("inspector.cause", cause, 316, 176, 150, 8, C_GOLD);
}

void host_ui_draw_inspector_mode(const simcore_world_t *world,
                                const host_selection_t *selection,
                                host_ui_mode_t mode,
                                const host_action_state_t *actions) {
    (void)actions;
    panel("inspector.panel", (Rectangle){ 312, 40, 160, 168 });
    label("inspector.title", "INSPEKTOR", 316, 44, 150, 8, C_MUTED);
    if (mode == HOST_UI_M3_3 && selection->kind == HOST_SELECT_BUILD) {
        draw_inspector_build(world);
    } else if (selection->kind == HOST_SELECT_CITIZEN) {
        draw_inspector_person(world, selection->id);
    } else if (selection->kind == HOST_SELECT_SITE) {
        draw_inspector_site(world, selection->id);
    } else if (selection->kind == HOST_SELECT_ROOM) {
        draw_inspector_room(world, selection->id);
    } else {
        label("inspector.name", "keine", 316, 54, 150, 16, C_DIM);
        label("inspector.none", "Klick auf Figur,", 316, 86, 150, 8, C_MUTED);
        label("inspector.none2", "Site oder Raum", 316, 98, 150, 8, C_MUTED);
    }
}

void host_ui_draw_inspector(const simcore_world_t *world,
                           const host_selection_t *selection) {
    host_ui_draw_inspector_mode(world, selection, HOST_UI_M3_2, NULL);
}
