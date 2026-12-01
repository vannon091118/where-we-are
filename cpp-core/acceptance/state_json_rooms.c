/* Raumausgaben: Typen, Trockenlauf und die Karte der Bauzellen. */
#include "state_json.h"

#include <stdio.h>

void emit_rooms(void) {
    printf("{\"rooms\":[");
    for (int32_t type = 0; type < SIMCORE_ROOM_TYPE_COUNT; ++type) {
        simcore_room_type_view_t view = { 0 };
        if (simcore_get_room_type(type, &view) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"type\":%d,\"width\":%d,\"height\":%d,\"branch\":%d,\"stone\":%d}",
               type ? "," : "", view.type, view.width, view.height,
               view.cost_branch, view.cost_stone);
    }
    printf("]}\n");
}

/* Baukosten der Stätten: die Seite zeigt den Preis, den der Kern bucht. */
void emit_site_costs(void) {
    printf("{\"siteCosts\":[");
    int first = 1;
    for (int32_t type = 0; type < SIMCORE_SITE_TYPE_COUNT; ++type) {
        int32_t stone = 0;
        int32_t wood = 0;
        if (simcore_get_site_build_cost(type, &stone, &wood) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"type\":%d,\"stone\":%d,\"wood\":%d}",
               first ? "" : ",", type, stone, wood);
        first = 0;
    }
    printf("]}\n");
}

void emit_plan(int32_t type, int32_t col, int32_t row, int32_t status,
               int32_t branch, int32_t stone) {
    simcore_room_type_view_t view = { 0 };
    int known = simcore_get_room_type(type, &view) == SIMCORE_OK;
    printf("{\"plan\":{\"ok\":%d,\"status\":%d,\"type\":%d,\"col\":%d,\"row\":%d,"
           "\"width\":%d,\"height\":%d,\"branch\":%d,\"stone\":%d}}\n",
           status == SIMCORE_OK ? 1 : 0, status, type, col, row,
           known ? view.width : 0, known ? view.height : 0, branch, stone);
}

/* Ein Zeichen je Feld: '.' baubar, 'o' belegt oder außerhalb, 'm' Material
   fehlt, 's' kein Lager, '?' anderer Grund. Die Seite malt nur nach. */
void emit_plans(const simcore_world_t *world, int32_t type) {
    simcore_room_type_view_t view = { 0 };
    if (simcore_get_room_type(type, &view) != SIMCORE_OK) {
        printf("{\"error\":\"type\"}\n");
        return;
    }
    printf("{\"plans\":{\"type\":%d,\"width\":%d,\"height\":%d,\"branch\":%d,"
           "\"stone\":%d,\"cols\":%d,\"rows\":%d,\"cells\":\"",
           type, view.width, view.height, view.cost_branch, view.cost_stone,
           SIMCORE_REGION_FIELD_COLS, SIMCORE_REGION_FIELD_ROWS);
    for (int32_t row = 0; row < SIMCORE_REGION_FIELD_ROWS; ++row) {
        for (int32_t col = 0; col < SIMCORE_REGION_FIELD_COLS; ++col) {
            simcore_result_t status = simcore_plan_room(world, type, col, row, NULL, NULL);
            char cell = '.';
            if (status == SIMCORE_ERR_ROOM_BLOCKED) {
                cell = 'o';
            } else if (status == SIMCORE_ERR_INSUFFICIENT_RESOURCE) {
                cell = 'm';
            } else if (status == SIMCORE_ERR_SITE_NOT_FOUND) {
                cell = 's';
            } else if (status != SIMCORE_OK) {
                cell = '?';
            }
            putchar(cell);
        }
    }
    printf("\"}}\n");
}
