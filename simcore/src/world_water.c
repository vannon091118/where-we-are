/* Wasser-Simulation (M3): deterministische Wasser-Level pro Zelle mit
   Doppelpuffer-Update, Quellen, Senken, Verdunstung und Permeabilität. */
#include "world_internal.h"

#include <string.h>

static int32_t clamp_level(int32_t value) {
    if (value < WATER_LEVEL_MIN) return WATER_LEVEL_MIN;
    if (value > WATER_LEVEL_MAX) return WATER_LEVEL_MAX;
    return value;
}

static int permeability_of(uint8_t cell_type) {
    switch (cell_type) {
    case SIMCORE_FIELD_WATER_DEEP:
    case SIMCORE_FIELD_WATER_SHALLOW:
        return 1000000;  /* Wasser: komplett durchlässig */
    case SIMCORE_FIELD_MUD:
        return 300000;   /* Schlamm: langsam sickert */
    case SIMCORE_FIELD_SAND:
        return 150000;   /* Sand: mittelmäßig */
    case SIMCORE_FIELD_GRASS:
    case SIMCORE_FIELD_GRASS_TUFT:
    case SIMCORE_FIELD_GRASS_DRY:
        return 80000;    /* Gras: wenig */
    case SIMCORE_FIELD_SOIL:
        return 120000;   /* Boden: etwas mehr */
    case SIMCORE_FIELD_FOREST:
        return 100000;   /* Wald */
    default:
        return 20000;    /* Stein, Berg, Klippe, Straße: fast undurchlässig */
    }
}

void world_water_init(simcore_world_t *world) {
    memset(world->water.current, 0, sizeof(world->water.current));
    memset(world->water.next, 0, sizeof(world->water.next));

    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            simcore_water_cell_t *cell = &world->water.current[y][x];
            cell->cell_type = WATER_CELL_DRY;
            cell->level_milli = 0;

            uint8_t terrain = world->terrain[y][x];
            if (terrain == SIMCORE_FIELD_WATER_DEEP
                || terrain == SIMCORE_FIELD_WATER_SHALLOW) {
                cell->cell_type = WATER_CELL_SOURCE;
                cell->level_milli = WATER_LEVEL_MAX;
            } else if (terrain == SIMCORE_FIELD_MUD) {
                cell->cell_type = WATER_CELL_SINK;
                cell->level_milli = WATER_LEVEL_MAX / 4;
            }
        }
    }
    world->water.tick_version = 1u;
}

static void water_spread(const simcore_world_t *world,
                         simcore_water_cell_t src[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS],
                         simcore_water_cell_t dst[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS],
                         int32_t y, int32_t x) {
    const simcore_water_cell_t *cell = &src[y][x];
    int32_t level = cell->level_milli;
    if (level <= 0) return;

    static const int32_t DX[4] = {0, 1, 0, -1};
    static const int32_t DY[4] = {-1, 0, 1, 0};

    int32_t total_out = 0;
    for (int dir = 0; dir < 4; ++dir) {
        int32_t nx = x + DX[dir];
        int32_t ny = y + DY[dir];
        if (nx < 0 || ny < 0 || nx >= SIMCORE_REGION_FIELD_COLS
            || ny >= SIMCORE_REGION_FIELD_ROWS) {
            continue;
        }
        const simcore_water_cell_t *n = &src[ny][nx];
        if (n->cell_type == WATER_CELL_IMPERMEABLE) continue;

        int32_t perm = permeability_of(n->cell_type == WATER_CELL_DRY
            ? world->terrain[ny][nx] : n->cell_type == WATER_CELL_SOURCE
            ? SIMCORE_FIELD_WATER_DEEP : SIMCORE_FIELD_MUD);
        int32_t flow = (level * perm) / 1000000;
        if (flow <= 0) flow = 1;
        if (flow > level) flow = level;
        total_out += flow;

        simcore_water_cell_t *target = &dst[ny][nx];
        target->level_milli += flow;
        if (target->level_milli > WATER_LEVEL_MAX) {
            target->level_milli = WATER_LEVEL_MAX;
        }
        target->cell_type = n->cell_type;
    }

    /* Rest bleibt in der Zelle. */
    simcore_water_cell_t *self = &dst[y][x];
    self->level_milli = level - total_out;
    if (self->level_milli < 0) self->level_milli = 0;
    self->cell_type = cell->cell_type;
}

void world_water_tick(simcore_world_t *world) {
    simcore_water_cell_t (*src)[SIMCORE_REGION_FIELD_COLS] = world->water.current;
    simcore_water_cell_t (*dst)[SIMCORE_REGION_FIELD_COLS] = world->water.next;

    /* Ziel erst leeren. */
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            dst[y][x].level_milli = 0;
            dst[y][x].cell_type = src[y][x].cell_type;
        }
    }

    /* Wasser verbreitet sich. */
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            water_spread(world, src, dst, y, x);
        }
    }

    /* Quellen füllen nach, Senken entleeren, Verdunstung. */
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            simcore_water_cell_t *cell = &dst[y][x];

            if (cell->cell_type == WATER_CELL_SOURCE) {
                cell->level_milli = clamp_level(cell->level_milli + WATER_SOURCE_INFLOW);
            } else if (cell->cell_type == WATER_CELL_SINK) {
                cell->level_milli = clamp_level(cell->level_milli - WATER_SOURCE_INFLOW / 4);
            }

            /* Verdunstung pro Tick. */
            int32_t evap = WATER_EVAPORATION / SIMCORE_REGION_FIELD_ROWS / SIMCORE_REGION_FIELD_COLS / 10;
            if (evap < 1) evap = 1;
            cell->level_milli = clamp_level(cell->level_milli - evap);
        }
    }

    /* Puffer tauschen. */
    memcpy(world->water.current, world->water.next, sizeof(world->water.next));
    world->water.tick_version += 1u;
}

int32_t world_water_level(const simcore_world_t *world, int32_t col, int32_t row) {
    if (col < 0 || row < 0 || col >= SIMCORE_REGION_FIELD_COLS
        || row >= SIMCORE_REGION_FIELD_ROWS) {
        return 0;
    }
    return world->water.current[row][col].level_milli;
}

simcore_result_t world_water_add(simcore_world_t *world, int32_t col, int32_t row,
                                 int32_t amount_milli) {
    if (col < 0 || row < 0 || col >= SIMCORE_REGION_FIELD_COLS
        || row >= SIMCORE_REGION_FIELD_ROWS || amount_milli < 0) {
        return SIMCORE_ERR_INVALID_ARG;
    }
    simcore_water_cell_t *cell = &world->water.current[row][col];
    cell->level_milli = clamp_level(cell->level_milli + amount_milli);
    return SIMCORE_OK;
}

size_t world_water_save_size(void) {
    /* Kopf: Tag-Version (4) + 5 Byte je Zelle (int32 Level + uint8 Typ). */
    return 4u + (size_t)SIMCORE_REGION_FIELD_ROWS * (size_t)SIMCORE_REGION_FIELD_COLS * 5u;
}

size_t world_water_serialize(const simcore_world_t *world, uint8_t *out) {
    size_t pos = 0;
    write_u32_le(out + pos, world->water.tick_version);
    pos += 4;
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            const simcore_water_cell_t *cell = &world->water.current[y][x];
            write_i32_le(out + pos, cell->level_milli);
            pos += 4;
            out[pos] = cell->cell_type;
            pos += 1;
        }
    }
    return pos;
}

simcore_result_t world_water_deserialize(simcore_world_t *world, const uint8_t *in,
                                         size_t size) {
    size_t needed = world_water_save_size();
    if (size < needed) {
        return SIMCORE_ERR_SAVE_CORRUPT;
    }
    size_t pos = 0;
    world->water.tick_version = read_u32_le(in + pos);
    pos += 4;
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            simcore_water_cell_t *cell = &world->water.current[y][x];
            cell->level_milli = read_i32_le(in + pos);
            pos += 4;
            cell->cell_type = in[pos];
            pos += 1;
        }
    }
    /* Next-Puffer auf Current kopieren für konsistenten Start. */
    memcpy(world->water.next, world->water.current, sizeof(world->water.current));
    return SIMCORE_OK;
}
