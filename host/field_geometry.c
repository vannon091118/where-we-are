#include "field_geometry.h"

#include <math.h>

float host_field_wrap_delta(float delta) {
    float width = HOST_WORLD_WIDTH;
    if (width <= 0.0f) return delta;
    delta = fmodf(delta, width);
    if (delta < -width * 0.5f) delta += width;
    if (delta >= width * 0.5f) delta -= width;
    return delta;
}

float host_field_wrap_x(float world_x) {
    float wrapped = fmodf(world_x, HOST_WORLD_WIDTH);
    return wrapped < 0.0f ? wrapped + HOST_WORLD_WIDTH : wrapped;
}

float host_field_clamp_y(float world_y) {
    if (world_y < 0.0f) return 0.0f;
    if (world_y > HOST_WORLD_HEIGHT) return HOST_WORLD_HEIGHT;
    return world_y;
}

float host_map_squeeze(float world_y) {
    float half = HOST_WORLD_HEIGHT * 0.5f;
    float latitude = (world_y - half) / half;
    if (latitude < -1.0f) latitude = -1.0f;
    if (latitude > 1.0f) latitude = 1.0f;
    float bulge = sqrtf(1.0f - latitude * latitude);
    if (bulge < 0.0f) bulge = 0.0f;
    return bulge;
}

int32_t host_field_col_at(float world_x) {
    int32_t col = (int32_t)floorf(host_field_wrap_x(world_x) / FIELD_WORLD);
    return simcore_field_col(col);
}

int32_t host_field_row_at(float world_y) {
    int32_t row = (int32_t)floorf(host_field_clamp_y(world_y) / FIELD_WORLD);
    return simcore_field_row(row);
}
