/* D-81: Gelaende-Rauschen der Region, in x periodisch. Der Rand ist keine
   Kante, sondern dieselbe Stelle von der anderen Seite. */
#include "world_terrain_internal.h"

uint32_t terrain_hash_at(uint64_t seed, int32_t x, int32_t y, uint32_t salt) {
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

static int32_t wrap_cell(int32_t value, int32_t count) {
    int32_t wrapped = value % count;
    return wrapped < 0 ? wrapped + count : wrapped;
}

int32_t terrain_value_noise(uint64_t seed, int32_t x, int32_t y, int32_t cell,
                            uint32_t salt) {
    int32_t cells = SIMCORE_REGION_FIELD_COLS / cell;
    int32_t gx = wrap_cell(x / cell, cells);
    int32_t gy = y / cell;
    int32_t fx = x % cell;
    int32_t fy = y % cell;
    int32_t tx = smooth1000(fx * 1000 / (cell - 1));
    int32_t ty = smooth1000(fy * 1000 / (cell - 1));
    int32_t right = wrap_cell(gx + 1, cells);
    int32_t top = lerp1000(terrain_hash_at(seed, gx, gy, salt),
                           terrain_hash_at(seed, right, gy, salt), tx);
    int32_t bottom = lerp1000(terrain_hash_at(seed, gx, gy + 1, salt),
                              terrain_hash_at(seed, right, gy + 1, salt), tx);
    return lerp1000(top, bottom, ty);
}

void terrain_blur_wrapped(
    const int16_t source[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS],
    int16_t target[SIMCORE_REGION_FIELD_ROWS][SIMCORE_REGION_FIELD_COLS]) {
    for (int32_t y = 0; y < SIMCORE_REGION_FIELD_ROWS; ++y) {
        for (int32_t x = 0; x < SIMCORE_REGION_FIELD_COLS; ++x) {
            int32_t sum = 0;
            int32_t weight = 0;
            for (int32_t dy = -1; dy <= 1; ++dy) {
                for (int32_t dx = -1; dx <= 1; ++dx) {
                    int32_t sx = x + dx;
                    int32_t sy = y + dy;
                    if (sy < 0 || sy >= SIMCORE_REGION_FIELD_ROWS) continue;
                    if (sx < 0) sx += SIMCORE_REGION_FIELD_COLS;
                    if (sx >= SIMCORE_REGION_FIELD_COLS) sx -= SIMCORE_REGION_FIELD_COLS;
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
