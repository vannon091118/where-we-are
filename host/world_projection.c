/* D-81: Ovalprojektion. Ein Chunk-Bild ist achsenparallel; die Stauchung
   haengt aber vom Breitengrad ab. Deshalb wird je Feldzeile ein Streifen aus
   dem Chunk gezeichnet. Ueber den Rand hinaus zaehlen Kopien der Welt. */
#include "world_projection.h"
#include "field_geometry.h"
#include "world_chunks.h"

#include <stdio.h>
#include <math.h>

#define CHUNK_WORLD ((float)HOST_CHUNK_FIELDS * FIELD_WORLD)

/* Laufwerte der Projektion fuer den P4-Beleg: dieselben Formeln, die gezeichnet
   werden, nicht nachgetragene Zahlen. */
void host_world_projection_write_json(FILE *out, float click_world_y) {
    fprintf(out, "  \"projection\": {\"model\": \"oval\", \"wrapX\": true, "
                 "\"clampY\": true, \"squeezeAtClick\": %.3f, "
                 "\"squeezeAtPole\": %.3f, \"wrapZoom\": %.2f, "
                 "\"field\": [%d, %d]},\n",
            (double)host_map_squeeze(click_world_y),
            (double)host_map_squeeze(0.0f), (double)HOST_MAP_WRAP_ZOOM,
            (int)SIMCORE_REGION_FIELD_COLS, (int)SIMCORE_REGION_FIELD_ROWS);
}

static void draw_row(host_world_view_t *view, int row) {
    const host_camera_t *camera = &view->camera;
    float scale = host_camera_vpx_per_world(camera);
    float world_y = ((float)row + 0.5f) * FIELD_WORLD;
    float squeeze = host_map_squeeze(world_y);
    float width = CHUNK_WORLD * squeeze * scale;
    if (width <= 0.0f) return;
    float top = (float)HOST_VIEW_H * 0.5f
        + ((float)row * FIELD_WORLD - camera->center_y) * scale;
    float height = FIELD_WORLD * scale;
    if (top + height < 0.0f || top > (float)HOST_VIEW_H) return;
    int cy = row / HOST_CHUNK_FIELDS;
    float texel_y = (float)((row - cy * HOST_CHUNK_FIELDS) * 16);
    int first = 0;
    int last = HOST_CHUNK_COLS - 1;
    if (camera->zoom >= HOST_MAP_WRAP_ZOOM) {
        float reach = (float)HOST_VIEW_W * 0.5f / (squeeze * scale) + CHUNK_WORLD;
        first = (int)floorf((camera->center_x - reach) / CHUNK_WORLD);
        last = (int)ceilf((camera->center_x + reach) / CHUNK_WORLD);
    }
    for (int index = first; index <= last; ++index) {
        int cx = index % HOST_CHUNK_COLS;
        if (cx < 0) cx += HOST_CHUNK_COLS;
        if (!view->chunk_ready[cy][cx]) continue;
        float left = (float)HOST_VIEW_W * 0.5f
            + ((float)index * CHUNK_WORLD - camera->center_x) * squeeze * scale;
        if (left + width < -1.0f || left > (float)HOST_VIEW_W + 1.0f) continue;
        Rectangle source = { 0.0f, texel_y, (float)HOST_CHUNK_TEXELS, 16.0f };
        Rectangle dest = { left, top, width, height };
        DrawTexturePro(view->chunks[cy][cx].texture, source, dest,
                       (Vector2){ 0, 0 }, 0.0f, WHITE);
    }
}

void host_world_projection_draw(host_world_view_t *view) {
    if (!view) return;
    float scale = host_camera_vpx_per_world(&view->camera);
    if (scale <= 0.0f) return;
    float half = (float)HOST_VIEW_H * 0.5f / scale;
    int first = (int)floorf((view->camera.center_y - half) / FIELD_WORLD) - 1;
    int last = (int)ceilf((view->camera.center_y + half) / FIELD_WORLD) + 1;
    if (first < 0) first = 0;
    if (last >= SIMCORE_REGION_FIELD_ROWS) last = SIMCORE_REGION_FIELD_ROWS - 1;
    for (int row = first; row <= last; ++row) draw_row(view, row);
}
