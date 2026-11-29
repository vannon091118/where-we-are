/* Feldkarte der Siedlungsregion (D-72).
   Der Kern erzeugt sie einmal aus Seed und Anker; danach ist sie Zustand:
   ein Byte je Feld, im Save und im Hash. Keine Anzeige rechnet sie nach. */
#include "world_internal.h"

#include <string.h>

#define SEA_DEEP 300
#define SEA_SHALLOW 340
#define MOUNTAIN_HEIGHT 780
#define MUDFLAT_HEIGHT 360

static uint32_t hash_at(uint64_t seed, int32_t x, int32_t y, uint32_t salt) {
    uint64_t value = seed
        ^ ((uint64_t)(uint32_t)x * UINT64_C(0x9E3779B97F4A7C15))
        ^ ((uint64_t)(uint32_t)y * UINT64_C(0xC2B2AE3D27D4EB4F))
        ^ ((uint64_t)salt * UINT64_C(0x165667B19E3779F9));
    value ^= value >> 30;
    value *= UINT64_C(0xBF58476D1CE4E5B9);
    value ^= value >> 27;
    value *= UINT64_C(0x94D049BB133111EB);
    value ^= value >> 31;
    return (uint32_t)(value >> 40) % 1001u;
}

static int32_t lerp1000(int32_t a, int32_t b, int32_t t) {
    return a + (b - a) * t / 1000;
}

static int32_t smooth1000(int32_t t) {
    int64_t value = t;
    return (int32_t)((value * value * (3000 - 2 * value)) / 1000000000);
}

static int32_t value_noise(uint64_t seed, int32_t x, int32_t y,
                           int32_t cell, uint32_t salt) {
    int32_t gx = x / cell;
    int32_t gy = y / cell;
    int32_t fx = x % cell;
    int32_t fy = y % cell;
    int32_t tx = smooth1000(fx * 1000 / (cell - 1));
    int32_t ty = smooth1000(fy * 1000 / (cell - 1));
    int32_t top = lerp1000(hash_at(seed, gx, gy, salt),
                           hash_at(seed, gx + 1, gy, salt), tx);
    int32_t bottom = lerp1000(hash_at(seed, gx, gy + 1, salt),
                              hash_at(seed, gx + 1, gy + 1, salt), tx);
    return lerp1000(top, bottom, ty);
}

static void blur_field(const int16_t source[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS],
                       int16_t target[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS]) {
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            int32_t sum = 0;
            int32_t weight = 0;
            for (int32_t dy = -1; dy <= 1; ++dy) {
                for (int32_t dx = -1; dx <= 1; ++dx) {
                    int32_t sx = x + dx;
                    int32_t sy = y + dy;
                    if (sx < 0 || sy < 0 || sx >= SIMCORE_REGION_FIELD_COLS
                        || sy >= SIMCORE_REGION_FIELD_ROWS) {
                        continue;
                    }
                    int32_t w = (dx == 0 && dy == 0) ? 4 : (dx == 0 || dy == 0) ? 2 : 1;
                    sum += source[sy][sx] * w;
                    weight += w;
                }
            }
            int32_t value = sum / weight;
            target[y][x] = (int16_t)(value < 0 ? 0 : value > 1000 ? 1000 : value);
        }
    }
}

static void mark_water(uint8_t water[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS],
                       int32_t x, int32_t y) {
    if (x >= 0 && y >= 0 && x < SIMCORE_REGION_FIELD_COLS && y < SIMCORE_REGION_FIELD_ROWS) {
        water[y][x] = 1;
    }
}

static void carve_river(uint64_t seed,
                        const int16_t height[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS],
                        uint8_t water[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS]) {
    int32_t x = 20 + (int32_t)(hash_at(seed, 0, 0, 11) % 88u);
    int32_t y = 0;
    uint8_t seen[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS];
    memset(seen, 0, sizeof(seen));
    for (int step = 0; step < 400; ++step) {
        if (x < 1 || y < 1 || x >= SIMCORE_REGION_FIELD_COLS - 1
            || y >= SIMCORE_REGION_FIELD_ROWS - 1) {
            break;
        }
        seen[y][x] = 1;
        mark_water(water, x, y);
        if (height[y][x] < SEA_SHALLOW + 20) break;
        int32_t best_x = x;
        int32_t best_y = y;
        int32_t best = height[y][x];
        for (int32_t dy = -1; dy <= 1; ++dy) {
            for (int32_t dx = -1; dx <= 1; ++dx) {
                if (dx == 0 && dy == 0) continue;
                int32_t nx = x + dx;
                int32_t ny = y + dy;
                if (nx < 1 || ny < 1 || nx >= SIMCORE_REGION_FIELD_COLS - 1
                    || ny >= SIMCORE_REGION_FIELD_ROWS - 1) {
                    continue;
                }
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
                int32_t nx = x + DX[dir];
                int32_t ny = y + DY[dir];
                if (nx < 0 || ny < 0 || nx >= SIMCORE_REGION_FIELD_COLS
                    || ny >= SIMCORE_REGION_FIELD_ROWS) {
                    continue;
                }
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
                int32_t nx = x + DX[dir];
                int32_t ny = y + DY[dir];
                if (nx < 0 || ny < 0 || nx >= SIMCORE_REGION_FIELD_COLS
                    || ny >= SIMCORE_REGION_FIELD_ROWS) {
                    continue;
                }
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
            uint32_t scatter = hash_at(world->seed, x, y, 21);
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
    uint32_t roll = hash_at(world->seed, x, y, 31);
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
    world->field_map = 1;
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
            int32_t n1 = value_noise(world->seed, x, y, 16, 1);
            int32_t n2 = value_noise(world->seed, x, y, 8, 2);
            int32_t n3 = value_noise(world->seed, x, y, 4, 3);
            height[y][x] = (int16_t)((n1 * 500 + n2 * 300 + n3 * 200) / 1000);
            int32_t m1 = value_noise(world->seed, x, y, 20, 4);
            int32_t m2 = value_noise(world->seed, x, y, 10, 5);
            moisture[y][x] = (int16_t)((m1 * 600 + m2 * 400) / 1000);
        }
    }
    for (int pass = 0; pass < 2; ++pass) {
        blur_field(height, scratch);
        memcpy(height, scratch, sizeof(height));
        blur_field(moisture, scratch);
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

simcore_result_t simcore_enable_field_map(simcore_world_t *world) {
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    world->field_map = 1;
    return SIMCORE_OK;
}
