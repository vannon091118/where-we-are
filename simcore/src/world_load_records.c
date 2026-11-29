/* Stätte-Sätze eines Saves lesen. Der Ablauf und die Prüfungen sind aus
   world_load.c hierher gewandert, damit die Ladefunktion unter der Hotzone
   bleibt. */
#include "world_load_records.h"

simcore_result_t world_load_sites(const uint8_t *buffer, uint32_t site_count,
                                  size_t *position,
                                  simcore_site_t sites[SIMCORE_MAX_SITES]) {
    size_t pos = *position;
    uint32_t stores = 0;
    for (uint32_t i = 0; i < site_count; ++i) {
        sites[i].id = read_u32_le(buffer + pos);
        pos += 4;
        sites[i].type_id = read_u32_le(buffer + pos);
        pos += 4;
        sites[i].x = read_i32_le(buffer + pos);
        pos += 4;
        sites[i].y = read_i32_le(buffer + pos);
        pos += 4;

        if (sites[i].id == 0
            || sites[i].type_id >= SIMCORE_SITE_TYPE_COUNT
            || (i > 0 && sites[i - 1].id >= sites[i].id)) {
            return SIMCORE_ERR_SAVE_CORRUPT;
        }
        /* Ein Lager je Siedlung: ein manipulierter Save mit zwei Zelten ist
           kein zweiter Zustand, sondern ein defekter Stand. */
        if (sites[i].type_id == (uint32_t)SIMCORE_SITE_STORE_TENT) {
            stores += 1;
            if (stores > 1) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }

        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            sites[i].lots[resource] = read_i64_le(buffer + pos);
            pos += 8;
            if (sites[i].lots[resource] < 0) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            sites[i].yield_amount[resource] = read_i64_le(buffer + pos);
            pos += 8;
            if (sites[i].yield_amount[resource] < 0) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
        for (int resource = 0; resource < SIMCORE_RES_COUNT; ++resource) {
            sites[i].yield_cap[resource] = read_i64_le(buffer + pos);
            pos += 8;
            if (sites[i].yield_cap[resource] < sites[i].yield_amount[resource]) {
                return SIMCORE_ERR_SAVE_CORRUPT;
            }
        }
    }
    *position = pos;
    return SIMCORE_OK;
}
