/* T2/D-81: Die Region ist eine Roehre. Diese Gruppe prueft die Naht selbst:
   x laeuft um, y klemmt am Pol, die abgeleiteten Werte folgen demselben Feld,
   und zwei Nachbarfelder ueber die Kante bleiben zusammenhaengend. */
#include "test_harness.h"

static int sample_same(const simcore_field_sample_t *a,
                       const simcore_field_sample_t *b) {
    return a->terrain == b->terrain && a->height == b->height
        && a->material == b->material && a->biome == b->biome;
}

static void seam_matches_other_side(simcore_world_t *world) {
    int same = 1;
    int flags = 1;
    for (int32_t row = 0; row < SIMCORE_REGION_FIELD_ROWS; ++row) {
        simcore_field_sample_t outside = { 0 };
        simcore_field_sample_t inside = { 0 };
        if (simcore_sample_field(world, -1, row, &outside) != SIMCORE_OK
            || simcore_sample_field(world, SIMCORE_REGION_FIELD_COLS - 1, row,
                                    &inside) != SIMCORE_OK) {
            same = 0;
            break;
        }
        if (!sample_same(&outside, &inside)) same = 0;
        if (!outside.wrapped_x || inside.wrapped_x) flags = 0;
        if (outside.col != SIMCORE_REGION_FIELD_COLS - 1) flags = 0;
        if (inside.col != SIMCORE_REGION_FIELD_COLS - 1) flags = 0;
        simcore_field_sample_t right = { 0 };
        simcore_field_sample_t first = { 0 };
        if (simcore_sample_field(world, SIMCORE_REGION_FIELD_COLS, row,
                                 &right) != SIMCORE_OK
            || simcore_sample_field(world, 0, row, &first) != SIMCORE_OK) {
            same = 0;
            break;
        }
        if (!sample_same(&right, &first)) same = 0;
        if (!right.wrapped_x) flags = 0;
        if (right.col != 0 || first.col != 0) flags = 0;
    }
    CHECK("sampling over the x seam returns the other side", same);
    CHECK("the seam reports itself without moving the value", flags);
}

static void seam_terrain_stays_connected(simcore_world_t *world) {
    simcore_field_view_t field = { 0 };
    int seam = 0;
    int inside = 0;
    if (simcore_get_field_terrain(world, &field) != SIMCORE_OK) {
        CHECK("seam pair differs no more than an interior pair", 0);
        return;
    }
    for (int32_t row = 0; row < field.height; ++row) {
        const uint8_t *cells = field.cells + row * field.width;
        if (cells[0] != cells[field.width - 1]) seam += 1;
        if (cells[0] != cells[1]) inside += 1;
    }
    /* Beide Paare sind Nachbarn; ein Bruch am Rand muesste deutlich mehr
       Wechsel zeigen als ein Paar mitten in der Karte. */
    CHECK("seam pair differs no more than an interior pair",
          seam <= inside + 12);
    printf("INFO: Nahtwechsel %d, Binnenwechsel %d von %d Zeilen\n", seam,
           inside, field.height);
}

static void poles_clamp_instead_of_wrapping(simcore_world_t *world) {
    int clamped = 1;
    int different = 0;
    for (int32_t col = 0; col < SIMCORE_REGION_FIELD_COLS; ++col) {
        simcore_field_sample_t north = { 0 };
        simcore_field_sample_t south = { 0 };
        simcore_field_sample_t top = { 0 };
        simcore_field_sample_t bottom = { 0 };
        if (simcore_sample_field(world, col, -1, &north) != SIMCORE_OK
            || simcore_sample_field(world, col, 0, &top) != SIMCORE_OK
            || simcore_sample_field(world, col, SIMCORE_REGION_FIELD_ROWS,
                                    &south) != SIMCORE_OK
            || simcore_sample_field(world, col,
                                    SIMCORE_REGION_FIELD_ROWS - 1,
                                    &bottom) != SIMCORE_OK) {
            clamped = 0;
            break;
        }
        if (!north.clamped_y || north.row != 0) clamped = 0;
        if (!south.clamped_y || south.row != SIMCORE_REGION_FIELD_ROWS - 1) clamped = 0;
        if (!sample_same(&north, &top) || !sample_same(&south, &bottom)) clamped = 0;
        if (!sample_same(&top, &bottom)) different += 1;
    }
    CHECK("the poles clamp instead of wrapping", clamped);
    CHECK("north and south stay different rows", different > 0);
}

static void derived_values_follow_the_field(simcore_world_t *world) {
    int consistent = 1;
    for (int32_t row = 0; row < SIMCORE_REGION_FIELD_ROWS; ++row) {
        for (int32_t col = 0; col < SIMCORE_REGION_FIELD_COLS; ++col) {
            simcore_field_sample_t sample = { 0 };
            if (simcore_sample_field(world, col, row, &sample) != SIMCORE_OK) {
                consistent = 0;
                break;
            }
            if (sample.height != simcore_field_height_of(sample.terrain)
                || sample.material != simcore_field_material_of(sample.terrain)
                || sample.biome != simcore_field_biome_of(row)) {
                consistent = 0;
                break;
            }
        }
    }
    CHECK("height, material and biome derive from the sampled field",
          consistent);
    CHECK("the equator is tropical and the rim is polar",
          simcore_field_biome_of(SIMCORE_REGION_FIELD_ROWS / 2)
              == SIMCORE_BIOME_TROPICAL
          && simcore_field_biome_of(0) == SIMCORE_BIOME_POLAR
          && simcore_field_biome_of(SIMCORE_REGION_FIELD_ROWS - 1)
              == SIMCORE_BIOME_POLAR);
}

static void seed_contract(void) {
    CHECK("the reference seed is stable",
          simcore_seed_reference() == UINT64_C(20261128));
    CHECK("a player seed is never the reference seed",
          simcore_seed_player(simcore_seed_reference())
              != simcore_seed_reference()
          && simcore_seed_player(0) != 0
          && simcore_seed_player(0) != simcore_seed_reference());
    CHECK("different entropy gives a different player seed",
          simcore_seed_player(1) != simcore_seed_player(2));
    CHECK("the same entropy replays the same player seed",
          simcore_seed_player(4711) == simcore_seed_player(4711));
    CHECK("the field carries generator version 2", SIMCORE_FIELD_VERSION == 2);
}

static void grid_wrap_matches_index_math(void) {
    CHECK("col wraps at the seam",
          simcore_field_col(-1) == SIMCORE_REGION_FIELD_COLS - 1
          && simcore_field_col(SIMCORE_REGION_FIELD_COLS) == 0
          && simcore_field_col(SIMCORE_REGION_FIELD_COLS + 5) == 5
          && simcore_field_col(-SIMCORE_REGION_FIELD_COLS - 5)
              == SIMCORE_REGION_FIELD_COLS - 5);
    CHECK("row clamps at the poles",
          simcore_field_row(-1) == 0
          && simcore_field_row(SIMCORE_REGION_FIELD_ROWS)
              == SIMCORE_REGION_FIELD_ROWS - 1
          && simcore_field_row(SIMCORE_REGION_FIELD_ROWS + 5)
              == SIMCORE_REGION_FIELD_ROWS - 1);
}

void run_field_tests(void) {
    grid_wrap_matches_index_math();
    seed_contract();
    simcore_world_t *world = new_world(simcore_seed_reference());
    if (!world) {
        CHECK("field world builds", 0);
        return;
    }
    seam_matches_other_side(world);
    seam_terrain_stays_connected(world);
    poles_clamp_instead_of_wrapping(world);
    derived_values_follow_the_field(world);
    simcore_destroy(world);
}
