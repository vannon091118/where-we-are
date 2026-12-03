/* Feldkarte der Siedlungsregion (D-72).
   Der Kern erzeugt sie einmal aus Seed und Anker; danach ist sie Zustand:
   ein Byte je Feld, im Save und im Hash. Keine Anzeige rechnet sie nach. */
#include "world_internal.h"
#include "world_terrain_internal.h"

#include <string.h>

#define SEA_DEEP 300
#define SEA_SHALLOW 340
#define MOUNTAIN_HEIGHT 780
#define MUDFLAT_HEIGHT 360

static void mark_water(uint8_t water[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS],
                       int32_t x, int32_t y) {
    if (y < 0 || y >= SIMCORE_REGION_FIELD_ROWS) return;
    water[y][simcore_field_col(x)] = 1;
}

static void carve_river(uint64_t seed,
                        const int16_t height[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS],
                        uint8_t water[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS]) {
    int32_t x = 20 + (int32_t)(terrain_hash_at(seed, 0, 0, 11) % 88u);
    int32_t y = 1;
    uint8_t seen[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    memset(seen, 0, sizeof(seen));
    for (int step = 0; step < 400; ++step) {
        if (y < 1 || y >= SIMCORE_REGION_FIELD_ROWS - 1) break;
        seen[y][x] = 1;
        mark_water(water, x, y);
        if (height[y][x] < SEA_SHALLOW + 20) break;
        int32_t best_x = x;
        int32_t best_y = y;
        int32_t best = height[y][x];
        for (int32_t dy = -1; dy <= 1; ++dy) {
            for (int32_t dx = -1; dx <= 1; ++dx) {
                if (dx == 0 && dy == 0) continue;
                int32_t nx = simcore_field_col(x + dx);
                int32_t ny = y + dy;
                if (ny < 1 || ny >= SIMCORE_REGION_FIELD_ROWS - 1) continue;
                if (seen[ny][nx]) continue;
                if (height[ny][nx] < best) {
                    best = height[ny][nx];
                    best_x = nx;
                    best_y = ny;
                }
            }
        }
        if (best_x == x && best_y == y) break;
        x = best_x;
        y = best_y;
    }
}

static void carve_pond(int32_t cx, int32_t cy,
                       uint8_t water[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS]) {
    for (int32_t dy = -2; dy <= 2; ++dy) {
        for (int32_t dx = -2; dx <= 2; ++dx) {
            if (dx * dx + dy * dy <= 5) mark_water(water, cx + dx, cy + dy);
        }
    }
}

static void classify(simcore_world_t *world,
                     const int16_t height[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS],
                     const int16_t moisture[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS],
                     const uint8_t water[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS]) {
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            int32_t h = height[y][x];
            int32_t m = moisture[y][x];
            uint8_t type;
            if (water[y][x] || h < SEA_SHALLOW) {
                type = h < SEA_DEEP ? SIMCORE_FIELD_WATER_DEEP : SIMCORE_FIELD_WATER_SHALLOW;
            } else if (h >= MOUNTAIN_HEIGHT) {
                type = SIMCORE_FIELD_MOUNTAIN;
            } else if (h < MUDFLAT_HEIGHT && m > 620) {
                type = SIMCORE_FIELD_MUD;
            } else if (h < 390 || m < 220) {
                type = SIMCORE_FIELD_SAND;
            } else if (m > 700 && h < 540) {
                type = SIMCORE_FIELD_SOIL;
            } else if (m > 620) {
                type = SIMCORE_FIELD_FOREST;
            } else if (m > 500) {
                type = SIMCORE_FIELD_GRASS_TUFT;
            } else if (m < 320) {
                type = SIMCORE_FIELD_GRASS_DRY;
            } else {
                type = SIMCORE_FIELD_GRASS;
            }
            world->terrain[y][x] = type;
        }
    }
    /* Ufer: Land neben Wasser bekommt eine gerichtete Kante. */
    static const int32_t DX[4] = {0, 1, 0, -1};
    static const int32_t DY[4] = {-1, 0, 1, 0};
    static const uint8_t SHORE[4] = {
        SIMCORE_FIELD_SHORE_N, SIMCORE_FIELD_SHORE_E,
        SIMCORE_FIELD_SHORE_S, SIMCORE_FIELD_SHORE_W
    };
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            uint8_t type = world->terrain[y][x];
            if (type == SIMCORE_FIELD_WATER_DEEP || type == SIMCORE_FIELD_WATER_SHALLOW
                || type == SIMCORE_FIELD_MOUNTAIN) {
                continue;
            }
            for (int dir = 0; dir < 4; ++dir) {
                int32_t nx = simcore_field_col(x + DX[dir]);
                int32_t ny = y + DY[dir];
                if (ny < 0 || ny >= SIMCORE_REGION_FIELD_ROWS) continue;
                uint8_t neighbour = world->terrain[ny][nx];
                if (neighbour == SIMCORE_FIELD_WATER_DEEP
                    || neighbour == SIMCORE_FIELD_WATER_SHALLOW) {
                    world->terrain[y][x] = SHORE[dir];
                    break;
                }
            }
        }
    }
    /* Klippen: die Landkante unter einem Massiv. */
    static const uint8_t CLIFF[4] = {
        SIMCORE_FIELD_CLIFF_N, SIMCORE_FIELD_CLIFF_E,
        SIMCORE_FIELD_CLIFF_S, SIMCORE_FIELD_CLIFF_W
    };
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            if (world->terrain[y][x] != SIMCORE_FIELD_MOUNTAIN) continue;
            for (int dir = 0; dir < 4; ++dir) {
                int32_t nx = simcore_field_col(x + DX[dir]);
                int32_t ny = y + DY[dir];
                if (ny < 0 || ny >= SIMCORE_REGION_FIELD_ROWS) continue;
                uint8_t neighbour = world->terrain[ny][nx];
                if (neighbour != SIMCORE_FIELD_WATER_DEEP
                    && neighbour != SIMCORE_FIELD_WATER_SHALLOW
                    && neighbour != SIMCORE_FIELD_MOUNTAIN) {
                    world->terrain[ny][nx] = CLIFF[dir];
                }
            }
        }
    }
    /* Streuung ist Zierde derselben Karte, kein zweiter Speicher. */
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            if (world->terrain[y][x] != SIMCORE_FIELD_GRASS) continue;
            uint32_t scatter = terrain_hash_at(world->seed, x, y, 21);
            if (scatter < 90) world->terrain[y][x] = SIMCORE_FIELD_GRASS_TUFT;
            else if (scatter > 930) world->terrain[y][x] = SIMCORE_FIELD_GRASS_DRY;
        }
    }
}

/* Der Hof ist Wiese, kein brauner Teppich: nur Footprints und Wege werden
   freier Boden. So bleibt das Gelände um den Anker begehbar und lesbar. */
static void stamp_meadow(simcore_world_t *world, int32_t x, int32_t y) {
    if (x < 0 || y < 0 || x >= SIMCORE_REGION_FIELD_COLS
        || y >= SIMCORE_REGION_FIELD_ROWS) {
        return;
    }
    uint8_t type = world->terrain[y][x];
    if (type == SIMCORE_FIELD_WATER_DEEP || type == SIMCORE_FIELD_WATER_SHALLOW
        || type == SIMCORE_FIELD_MOUNTAIN) {
        return;
    }
    uint32_t roll = terrain_hash_at(world->seed, x, y, 31);
    if (roll < 80) world->terrain[y][x] = SIMCORE_FIELD_GRASS_TUFT;
    else if (roll > 940) world->terrain[y][x] = SIMCORE_FIELD_GRASS_DRY;
    else world->terrain[y][x] = SIMCORE_FIELD_GRASS;
}

static void stamp_road(simcore_world_t *world, int32_t x, int32_t y, int horizontal) {
    if (x < 0 || y < 0 || x >= SIMCORE_REGION_FIELD_COLS
        || y >= SIMCORE_REGION_FIELD_ROWS) {
        return;
    }
    uint8_t type = world->terrain[y][x];
    if (type == SIMCORE_FIELD_WATER_DEEP || type == SIMCORE_FIELD_WATER_SHALLOW) {
        world->terrain[y][x] = SIMCORE_FIELD_FORD;
        return;
    }
    if (type == SIMCORE_FIELD_MOUNTAIN || type == SIMCORE_FIELD_CLIFF_N
        || type == SIMCORE_FIELD_CLIFF_E || type == SIMCORE_FIELD_CLIFF_S
        || type == SIMCORE_FIELD_CLIFF_W) {
        return;
    }
    uint8_t road = horizontal ? SIMCORE_FIELD_ROAD_H : SIMCORE_FIELD_ROAD_V;
    if ((type == SIMCORE_FIELD_ROAD_H && !horizontal)
        || (type == SIMCORE_FIELD_ROAD_V && horizontal)) {
        world->terrain[y][x] = SIMCORE_FIELD_ROAD_CROSS;
    } else {
        world->terrain[y][x] = road;
    }
}

void world_terrain_generate(simcore_world_t *world) {
    int16_t height[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    int16_t moisture[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    int16_t scratch[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    uint8_t water[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    memset(water, 0, sizeof(water));
    world->terrain_version = SIMCORE_FIELD_VERSION;
    world->terrain_anchor_x = SIMCORE_FIELD_SETTLEMENT_X;
    world->terrain_anchor_y = SIMCORE_FIELD_SETTLEMENT_Y;
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            int32_t n1 = terrain_value_noise(world->seed, x, y, 16, 1);
            int32_t n2 = terrain_value_noise(world->seed, x, y, 8, 2);
            int32_t n3 = terrain_value_noise(world->seed, x, y, 4, 3);
            height[y][x] = (int16_t)((n1 * 500 + n2 * 300 + n3 * 200) / 1000);
            int32_t m1 = terrain_value_noise(world->seed, x, y, 20, 4);
            int32_t m2 = terrain_value_noise(world->seed, x, y, 10, 5);
            moisture[y][x] = (int16_t)((m1 * 600 + m2 * 400) / 1000);
        }
    }
    for (int pass = 0; pass < 2; ++pass) {
        terrain_blur_wrapped(height, scratch);
        memcpy(height, scratch, sizeof(height));
        terrain_blur_wrapped(moisture, scratch);
        memcpy(moisture, scratch, sizeof(moisture));
    }
    carve_river(world->seed, height, water);
    carve_pond(world->terrain_anchor_x + 12, world->terrain_anchor_y + 4, water);
    classify(world, height, moisture, water);
    /* Der Hof: ein begehbarer Fleck um den Anker, ohne das Wasser zu füllen. */
    for (int32_t y = world->terrain_anchor_y - 12; y <= world->terrain_anchor_y + 11; ++y) {
        for (int32_t x = world->terrain_anchor_x - 16; x <= world->terrain_anchor_x + 15; ++x) {
            stamp_meadow(world, x, y);
        }
    }
    /* Weg zur Wasserstelle; Furt, wo er den Fluss kreuzt. */
    int32_t road_y = world->terrain_anchor_y + 5;
    for (int32_t x = world->terrain_anchor_x + 1; x <= world->terrain_anchor_x + 13; ++x) {
        stamp_road(world, x, road_y, 1);
    }
    for (int32_t y = world->terrain_anchor_y + 1; y <= road_y; ++y) {
        stamp_road(world, world->terrain_anchor_x + 13, y, 0);
    }
}

int world_field_buildable(const simcore_world_t *world, int32_t col, int32_t row) {
    if (!world || col < 0 || row < 0 || col >= SIMCORE_REGION_FIELD_COLS
        || row >= SIMCORE_REGION_FIELD_ROWS) {
        return 0;
    }
    switch (world->terrain[row][col]) {
    case SIMCORE_FIELD_GRASS:
    case SIMCORE_FIELD_GRASS_TUFT:
    case SIMCORE_FIELD_GRASS_DRY:
    case SIMCORE_FIELD_SAND:
    case SIMCORE_FIELD_SHORE_N:
    case SIMCORE_FIELD_SHORE_E:
    case SIMCORE_FIELD_SHORE_S:
    case SIMCORE_FIELD_SHORE_W:
    case SIMCORE_FIELD_CLEAR:
    case SIMCORE_FIELD_SOIL:
    case SIMCORE_FIELD_ROAD_H:
    case SIMCORE_FIELD_ROAD_V:
    case SIMCORE_FIELD_ROAD_CROSS:
    case SIMCORE_FIELD_FORD:
    case SIMCORE_FIELD_MUD:
        return 1;
    default:
        return 0;
    }
}

simcore_result_t simcore_generate_terrain(simcore_world_t *world) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    world_terrain_generate(world);
    for (uint32_t i = 0; i < world->site_count; ++i) {
        int32_t w = 0;
        int32_t h = 0;
        world_site_span(world->sites[i].type_id, &w, &h);
        world_terrain_stamp_site(world, world->sites[i].x, world->sites[i].y, w, h);
    }
    return SIMCORE_OK;
}

