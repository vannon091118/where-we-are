/* D-81: Sampler der Region. x laeuft um, y klemmt am Pol; die abgeleiteten
   Werte kommen aus demselben Feld. Keine Anzeige rechnet das nach. */
#include "world_internal.h"
#include "simcore_field.h"

int32_t simcore_field_col(int32_t col) {
    int32_t width = SIMCORE_REGION_FIELD_COLS;
    int32_t wrapped = col % width;
    return wrapped < 0 ? wrapped + width : wrapped;
}

int32_t simcore_field_row(int32_t row) {
    if (row < 0) return 0;
    if (row >= SIMCORE_REGION_FIELD_ROWS) return SIMCORE_REGION_FIELD_ROWS - 1;
    return row;
}

uint8_t simcore_field_height_of(uint8_t terrain) {
    switch (terrain) {
    case SIMCORE_FIELD_WATER_DEEP:
        return 0;
    case SIMCORE_FIELD_WATER_SHALLOW:
    case SIMCORE_FIELD_FORD:
        return 1;
    case SIMCORE_FIELD_MOUNTAIN:
    case SIMCORE_FIELD_CLIFF_N:
    case SIMCORE_FIELD_CLIFF_E:
    case SIMCORE_FIELD_CLIFF_S:
    case SIMCORE_FIELD_CLIFF_W:
        return 3;
    default:
        return 2;
    }
}

uint8_t simcore_field_material_of(uint8_t terrain) {
    switch (terrain) {
    case SIMCORE_FIELD_WATER_DEEP:
    case SIMCORE_FIELD_WATER_SHALLOW:
    case SIMCORE_FIELD_FORD:
        return SIMCORE_MATERIAL_WATER;
    case SIMCORE_FIELD_SAND:
    case SIMCORE_FIELD_SHORE_N:
    case SIMCORE_FIELD_SHORE_E:
    case SIMCORE_FIELD_SHORE_S:
    case SIMCORE_FIELD_SHORE_W:
        return SIMCORE_MATERIAL_SAND;
    case SIMCORE_FIELD_MOUNTAIN:
    case SIMCORE_FIELD_CLIFF_N:
    case SIMCORE_FIELD_CLIFF_E:
    case SIMCORE_FIELD_CLIFF_S:
    case SIMCORE_FIELD_CLIFF_W:
        return SIMCORE_MATERIAL_STONE;
    case SIMCORE_FIELD_FOREST:
        return SIMCORE_MATERIAL_WOOD;
    case SIMCORE_FIELD_MUD:
    case SIMCORE_FIELD_SOIL:
    case SIMCORE_FIELD_GRASS:
    case SIMCORE_FIELD_GRASS_TUFT:
    case SIMCORE_FIELD_GRASS_DRY:
    case SIMCORE_FIELD_CLEAR:
    case SIMCORE_FIELD_ROAD_H:
    case SIMCORE_FIELD_ROAD_V:
    case SIMCORE_FIELD_ROAD_CROSS:
        return SIMCORE_MATERIAL_SOIL;
    default:
        return SIMCORE_MATERIAL_NONE;
    }
}

uint8_t simcore_field_biome_of(int32_t row) {
    /* Vier Baender spiegeln sich um den Aequator; der Rand ist polar. */
    int32_t band = SIMCORE_REGION_FIELD_ROWS / 8;
    int32_t r = simcore_field_row(row);
    int32_t distance = r <= SIMCORE_REGION_FIELD_ROWS / 2
        ? r : SIMCORE_REGION_FIELD_ROWS - 1 - r;
    if (distance < band) return SIMCORE_BIOME_POLAR;
    if (distance < band * 2) return SIMCORE_BIOME_BOREAL;
    if (distance < band * 3) return SIMCORE_BIOME_TEMPERATE;
    return SIMCORE_BIOME_TROPICAL;
}

simcore_result_t simcore_sample_field(const simcore_world_t *world, int32_t col,
                                      int32_t row,
                                      simcore_field_sample_t *out_sample) {
    if (!out_sample) return SIMCORE_ERR_INVALID_ARG;
    simcore_result_t ready = require_world(world);
    if (ready != SIMCORE_OK) return ready;
    int32_t wrapped = simcore_field_col(col);
    int32_t clamped = simcore_field_row(row);
    uint8_t terrain = world->terrain[clamped][wrapped];
    out_sample->col = wrapped;
    out_sample->row = clamped;
    out_sample->terrain = terrain;
    out_sample->height = simcore_field_height_of(terrain);
    out_sample->material = simcore_field_material_of(terrain);
    out_sample->biome = simcore_field_biome_of(clamped);
    out_sample->wrapped_x = (uint8_t)(col != wrapped);
    out_sample->clamped_y = (uint8_t)(row != clamped);
    return SIMCORE_OK;
}

uint64_t simcore_seed_reference(void) {
    return (uint64_t)SIMCORE_REFERENCE_SEED;
}

uint64_t simcore_seed_player(uint64_t entropy) {
    /* SplitMix64: aus einer beliebigen Eingabe wird ein reproduzierbarer Seed.
       Null und der Referenzwert sind fuer einen Spiel-Lauf gesperrt. */
    uint64_t value = entropy + UINT64_C(0x9E3779B97F4A7C15);
    value = (value ^ (value >> 30)) * UINT64_C(0xBF58476D1CE4E5B9);
    value = (value ^ (value >> 27)) * UINT64_C(0x94D049BB133111EB);
    value ^= value >> 31;
    while (value == 0 || value == (uint64_t)SIMCORE_REFERENCE_SEED) {
        value += UINT64_C(0x9E3779B97F4A7C15);
    }
    return value;
}
