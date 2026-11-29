/* Chunk-Bake des Weltbilds: Felder in 256x256-Texturen, Point-Filter,
   nur sichtbare Chunks. Der Host liest die Kernkarte, er erzeugt sie nicht. */
#include "world_chunks.h"

#include <math.h>
#include <stddef.h>

#define FIELD_WORLD 32.0f

static const char *const FIELD_ASSET[SIMCORE_FIELD_COUNT] = {
    "grass", "grass-tuft", "grass-dry", "forest-floor", "sand",
    "water-shallow", "water-deep", "mountain",
    "cliff-n", "cliff-e", "cliff-s", "cliff-w",
    "shore-n", "shore-e", "shore-s", "shore-w",
    "clear-ground", "soil-fertile", "road-h", "road-v", "road-cross",
    "ford", "mud",
};

static uint32_t mix(uint32_t x, uint32_t y, uint32_t salt) {
    uint32_t h = x * 374761393u + y * 668265263u + salt * 2246822519u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static const char *field_asset(uint8_t type, int32_t x, int32_t y) {
    if (type >= SIMCORE_FIELD_COUNT) type = SIMCORE_FIELD_GRASS;
    uint32_t h = mix((uint32_t)x, (uint32_t)y, 7);
    if (type == SIMCORE_FIELD_GRASS) {
        static const char *const variants[] = {
            "grass", "grass-b", "grass-c", "grass-wildflower"
        };
        return variants[h % 4u];
    }
    if (type == SIMCORE_FIELD_GRASS_DRY) {
        static const char *const variants[] = {"grass-dry", "grass-dry-b"};
        return variants[h % 2u];
    }
    if (type == SIMCORE_FIELD_GRASS_TUFT) {
        static const char *const variants[] = {"grass-tuft", "grass-tuft-b"};
        return variants[h % 2u];
    }
    if (type == SIMCORE_FIELD_FOREST) {
        static const char *const variants[] = {
            "forest-floor", "forest-floor-b", "forest-floor-roots"
        };
        return variants[h % 3u];
    }
    if (type == SIMCORE_FIELD_SAND) {
        static const char *const variants[] = {"sand", "sand-b", "sand-pebbles"};
        return variants[h % 3u];
    }
    /* Wasser bekommt seine animierten Basisframes im dynamischen Pass. */
    return FIELD_ASSET[type];
}

static bool bake_chunk(host_world_view_t *view, const simcore_field_view_t *field,
                       int cx, int cy) {
    RenderTexture2D chunk = LoadRenderTexture(HOST_CHUNK_TEXELS, HOST_CHUNK_TEXELS);
    if (chunk.texture.id == 0) return false;
    SetTextureFilter(chunk.texture, TEXTURE_FILTER_POINT);
    BeginTextureMode(chunk);
    ClearBackground(BLANK);
    for (int fy = 0; fy < HOST_CHUNK_FIELDS; ++fy) {
        int32_t gy = cy * HOST_CHUNK_FIELDS + fy;
        for (int fx = 0; fx < HOST_CHUNK_FIELDS; ++fx) {
            int32_t gx = cx * HOST_CHUNK_FIELDS + fx;
            uint8_t type = field->cells[gy * field->width + gx];
            const host_asset_t *tile =
                host_asset_find(view->assets, field_asset(type, gx, gy));
            if (!tile) tile = host_asset_find(view->assets, "grass");
            if (!tile) continue;
            host_asset_draw(view->assets, tile, 0, (float)(fx * 16),
                            (float)(fy * 16), 1, WHITE);
        }
    }
    EndTextureMode();
    view->chunks[cy][cx] = chunk;
    view->chunk_ready[cy][cx] = true;
    return true;
}

/* Bewegte Felder werden nicht in die statischen Chunk-Texturen gebacken.
   Alle Sprites kommen aus derselben Atlastextur; Raylib kann die Quads so
   innerhalb seines normalen Texture-Batches gruppieren. */
void host_world_chunks_draw_animated(host_world_view_t *view,
                                     const simcore_field_view_t *field,
                                     float elapsed_seconds) {
    if (!view || !field || !view->assets) return;
    Rectangle bounds = host_camera_world_bounds(&view->camera);
    int x0 = (int)floorf(bounds.x / FIELD_WORLD) - 1;
    int y0 = (int)floorf(bounds.y / FIELD_WORLD) - 1;
    int x1 = (int)ceilf((bounds.x + bounds.width) / FIELD_WORLD) + 1;
    int y1 = (int)ceilf((bounds.y + bounds.height) / FIELD_WORLD) + 1;
    if (x0 < 0) x0 = 0;
    if (y0 < 0) y0 = 0;
    if (x1 >= field->width) x1 = field->width - 1;
    if (y1 >= field->height) y1 = field->height - 1;

    const host_asset_t *shallow = host_asset_find(view->assets, "water-shallow");
    const host_asset_t *deep = host_asset_find(view->assets, "water-deep");
    const host_asset_t *glint = host_asset_find(view->assets, "water-glint");
    const host_asset_t *wind = host_asset_find(view->assets, "grass-wind");
    float scale = view->camera.zoom;

    for (int y = y0; y <= y1; ++y) {
        for (int x = x0; x <= x1; ++x) {
            uint8_t type = field->cells[y * field->width + x];
            uint32_t phase_hash = mix((uint32_t)x, (uint32_t)y, 607u);
            float phase = (float)(phase_hash % 1000u) / 1000.0f;
            Vector2 at = host_camera_world_to_view(
                &view->camera, (float)x * FIELD_WORLD,
                (float)y * FIELD_WORLD);
            float px = floorf(at.x);
            float py = floorf(at.y);

            if (type == SIMCORE_FIELD_WATER_SHALLOW
                || type == SIMCORE_FIELD_WATER_DEEP) {
                const host_asset_t *water =
                    type == SIMCORE_FIELD_WATER_SHALLOW ? shallow : deep;
                if (water) {
                    int frame = host_asset_frame(water, elapsed_seconds + phase);
                    host_asset_draw_f(view->assets, water, frame, px, py,
                                       scale, WHITE);
                }
                if (glint && phase_hash % 5u == 0u) {
                    int frame = host_asset_frame(glint, elapsed_seconds + phase);
                    host_asset_draw_f(view->assets, glint, frame, px, py,
                                       scale, WHITE);
                }
            } else if ((type == SIMCORE_FIELD_GRASS
                        || type == SIMCORE_FIELD_GRASS_TUFT
                        || type == SIMCORE_FIELD_GRASS_DRY)
                       && wind && phase_hash % 13u == 0u) {
                int frame = host_asset_frame(wind, elapsed_seconds + phase);
                host_asset_draw_f(view->assets, wind, frame, px, py,
                                   scale, WHITE);
            }
        }
    }
}

void host_world_chunks_ensure(host_world_view_t *view,
                              const simcore_field_view_t *field) {
    Rectangle bounds = host_camera_world_bounds(&view->camera);
    int cx0 = (int)floorf(bounds.x / 512.0f);
    int cy0 = (int)floorf(bounds.y / 512.0f);
    int cx1 = (int)floorf((bounds.x + bounds.width) / 512.0f);
    int cy1 = (int)floorf((bounds.y + bounds.height) / 512.0f);
    if (cx0 < 0) cx0 = 0;
    if (cy0 < 0) cy0 = 0;
    if (cx1 >= HOST_CHUNK_COLS) cx1 = HOST_CHUNK_COLS - 1;
    if (cy1 >= HOST_CHUNK_ROWS) cy1 = HOST_CHUNK_ROWS - 1;
    for (int cy = cy0; cy <= cy1; ++cy) {
        for (int cx = cx0; cx <= cx1; ++cx) {
            if (!view->chunk_ready[cy][cx]) bake_chunk(view, field, cx, cy);
        }
    }
}

void host_world_chunks_draw(host_world_view_t *view) {
    Rectangle bounds = host_camera_world_bounds(&view->camera);
    float size = (float)HOST_CHUNK_TEXELS * view->camera.zoom;
    for (int cy = 0; cy < HOST_CHUNK_ROWS; ++cy) {
        for (int cx = 0; cx < HOST_CHUNK_COLS; ++cx) {
            if (!view->chunk_ready[cy][cx]) continue;
            float world_x = (float)(cx * HOST_CHUNK_FIELDS) * FIELD_WORLD;
            float world_y = (float)(cy * HOST_CHUNK_FIELDS) * FIELD_WORLD;
            if (world_x + 512.0f < bounds.x || world_x > bounds.x + bounds.width
                || world_y + 512.0f < bounds.y
                || world_y > bounds.y + bounds.height) {
                continue;
            }
            Vector2 at = host_camera_world_to_view(&view->camera, world_x, world_y);
            Rectangle source = {
                0, 0, (float)HOST_CHUNK_TEXELS, -(float)HOST_CHUNK_TEXELS
            };
            Rectangle dest = { at.x, at.y, size, size };
            DrawTexturePro(view->chunks[cy][cx].texture, source, dest,
                           (Vector2){0, 0}, 0.0f, WHITE);
        }
    }
}
