/* Chunk-Bake des Weltbilds: Felder in 256x256-Texturen, Point-Filter,
   nur sichtbare Chunks. Der Host liest die Kernkarte, er erzeugt sie nicht. */
#include "world_chunks.h"
#include "field_geometry.h"
#include "world_projection.h"

#include <math.h>
#include <stddef.h>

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

/* Statische Streuung je Feld. Dieselbe Verteilung wie bisher, aber einmal je
   Chunk gebacken statt als Entity je Frame sortiert. */
static const char *scatter_asset(uint8_t type, int32_t x, int32_t y,
                                 bool *shadow) {
    uint32_t h = mix((uint32_t)x, (uint32_t)y, 91);
    *shadow = false;
    if (type == SIMCORE_FIELD_FOREST) {
        if (h % 7u == 0u) {
            *shadow = true;
            if (h % 5u == 0u) return "tree-bare";
            return (h & 1u) ? "tree" : "tree-pine";
        }
        return NULL;
    }
    if (type == SIMCORE_FIELD_GRASS || type == SIMCORE_FIELD_GRASS_TUFT
        || type == SIMCORE_FIELD_GRASS_DRY) {
        if (h % 97u == 0u) {
            *shadow = true;
            return (h & 1u) ? "tree" : "tree-pine";
        }
        if (h % 83u == 0u) return (h % 3u == 0u) ? "bush-berry" : "bush";
        if (h % 151u == 0u) return (h & 1u) ? "pile-stone" : "stone-scatter";
        if (h % 211u == 0u) return "pile-wood";
        return NULL;
    }
    if (type == SIMCORE_FIELD_SAND || type == SIMCORE_FIELD_SHORE_N
        || type == SIMCORE_FIELD_SHORE_E || type == SIMCORE_FIELD_SHORE_S
        || type == SIMCORE_FIELD_SHORE_W) {
        if (h % 61u == 0u) return "reed";
    }
    return NULL;
}

/* Der Footprint ist Kernregel: der Host fragt, statt ihn aus Zeichnungen zu
   raten. Belegte Felder tragen keine Streuung. */
static bool field_occupied(const simcore_world_t *world, int32_t gx,
                           int32_t gy) {
    uint32_t site = 0;
    return simcore_get_site_at(world, gx, gy, &site) == SIMCORE_OK && site != 0;
}

static bool bake_chunk(host_world_view_t *view, const simcore_field_view_t *field,
                       int cx, int cy, simcore_world_t *world) {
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
    /* Ein Chunk-Texel ist ein halber Weltpunkt (ein Feld = 32 Weltpunkte =
       16 Texel). Streuung steht am Fuss im Chunk-Raum, Massstab 1. */
    const float texel_per_world =
        (float)HOST_CHUNK_TEXELS / ((float)HOST_CHUNK_FIELDS * FIELD_WORLD);
    for (int fy = 0; fy < HOST_CHUNK_FIELDS; ++fy) {
        int32_t gy = cy * HOST_CHUNK_FIELDS + fy;
        for (int fx = 0; fx < HOST_CHUNK_FIELDS; ++fx) {
            int32_t gx = cx * HOST_CHUNK_FIELDS + fx;
            if (field_occupied(world, gx, gy)) continue;
            bool shadow = false;
            const char *key = scatter_asset(field->cells[gy * field->width + gx],
                                            gx, gy, &shadow);
            if (!key) continue;
            const host_asset_t *asset = host_asset_find(view->assets, key);
            if (!asset) continue;
            uint32_t h = mix((uint32_t)gx, (uint32_t)gy, 155);
            float jitter_x = ((float)(h & 255u) / 255.0f - 0.5f) * 10.0f;
            float jitter_y = ((float)((h >> 8) & 255u) / 255.0f - 0.5f) * 6.0f;
            float world_x = ((float)gx + 0.5f) * FIELD_WORLD + jitter_x;
            float world_y = ((float)gy + 0.95f) * FIELD_WORLD + jitter_y;
            float lx = (world_x - (float)(cx * HOST_CHUNK_FIELDS) * FIELD_WORLD)
                       * texel_per_world;
            float ly = (world_y - (float)(cy * HOST_CHUNK_FIELDS) * FIELD_WORLD)
                       * texel_per_world;
            if (shadow) {
                host_asset_draw_shadow_f(view->assets, asset, 0, lx, ly, 1.0f);
            } else {
                host_asset_draw_foot_f(view->assets, asset, 0, lx, ly, 1.0f,
                                       WHITE);
            }
        }
    }
    EndTextureMode();
    view->chunks[cy][cx] = chunk;
    view->chunk_ready[cy][cx] = true;
    return true;
}

/* Bewegte Felder bleiben im Atlas-Batch, nicht in den statischen Texturen. */
void host_world_chunks_draw_animated(host_world_view_t *view,
                                     const simcore_field_view_t *field,
                                     float elapsed_seconds) {
    if (!view || !field || !view->assets) return;
    if (view->camera.zoom < HOST_MAP_WRAP_ZOOM) return;
    float scale = view->camera.zoom;
    float pixel = host_camera_vpx_per_world(&view->camera);
    if (pixel <= 0.0f) return;
    int y0 = (int)floorf((view->camera.center_y
                          - (float)HOST_VIEW_H * 0.5f / pixel) / FIELD_WORLD) - 1;
    int y1 = (int)ceilf((view->camera.center_y
                         + (float)HOST_VIEW_H * 0.5f / pixel) / FIELD_WORLD) + 1;
    if (y0 < 0) y0 = 0;
    if (y1 >= field->height) y1 = field->height - 1;

    const host_asset_t *shallow = host_asset_find(view->assets, "water-shallow");
    const host_asset_t *deep = host_asset_find(view->assets, "water-deep");
    const host_asset_t *glint = host_asset_find(view->assets, "water-glint");
    const host_asset_t *wind = host_asset_find(view->assets, "grass-wind");

    for (int y = y0; y <= y1; ++y) {
        float world_y = ((float)y + 0.5f) * FIELD_WORLD;
        float squeeze = host_map_squeeze(world_y);
        float step = FIELD_WORLD * squeeze * pixel;
        if (step < 2.0f) continue;
        int x0 = (int)floorf((view->camera.center_x
                              - (float)HOST_VIEW_W * 0.5f / step) / FIELD_WORLD) - 1;
        int x1 = (int)ceilf((view->camera.center_x
                             + (float)HOST_VIEW_W * 0.5f / step) / FIELD_WORLD) + 1;
        for (int slot = x0; slot <= x1; ++slot) {
            int x = slot % field->width;
            if (x < 0) x += field->width;
            uint8_t type = field->cells[y * field->width + x];
            uint32_t phase_hash = mix((uint32_t)x, (uint32_t)y, 607u);
            float phase = (float)(phase_hash % 1000u) / 1000.0f;
            float px = floorf((float)HOST_VIEW_W * 0.5f
                + host_field_wrap_delta((float)x * FIELD_WORLD
                                        - view->camera.center_x)
                    * squeeze * pixel);
            float py = floorf((float)HOST_VIEW_H * 0.5f
                + ((float)y * FIELD_WORLD - view->camera.center_y) * pixel);
            float wide = scale * squeeze;

            if (type == SIMCORE_FIELD_WATER_SHALLOW
                || type == SIMCORE_FIELD_WATER_DEEP) {
                const host_asset_t *water =
                    type == SIMCORE_FIELD_WATER_SHALLOW ? shallow : deep;
                if (water) {
                    int frame = host_asset_frame(water, elapsed_seconds + phase);
                    host_asset_draw_f_scaled(view->assets, water, frame, px, py,
                                             wide, scale, WHITE);
                }
                if (glint && phase_hash % 5u == 0u) {
                    int frame = host_asset_frame(glint, elapsed_seconds + phase);
                    host_asset_draw_f_scaled(view->assets, glint, frame, px, py,
                                             wide, scale, WHITE);
                }
            } else if ((type == SIMCORE_FIELD_GRASS
                        || type == SIMCORE_FIELD_GRASS_TUFT
                        || type == SIMCORE_FIELD_GRASS_DRY)
                       && wind && phase_hash % 13u == 0u) {
                int frame = host_asset_frame(wind, elapsed_seconds + phase);
                host_asset_draw_f_scaled(view->assets, wind, frame, px, py,
                                         wide, scale, WHITE);
            }
        }
    }
}

void host_world_chunks_ensure(host_world_view_t *view,
                              const simcore_field_view_t *field,
                              simcore_world_t *world) {
    if (!view || !field) return;
    /* 8x5 Chunks: einmal backen ist billiger als die Sicht je Frame. */
    for (int cy = 0; cy < HOST_CHUNK_ROWS; ++cy) {
        for (int cx = 0; cx < HOST_CHUNK_COLS; ++cx) {
            if (!view->chunk_ready[cy][cx]) bake_chunk(view, field, cx, cy, world);
        }
    }
}

void host_world_chunks_draw(host_world_view_t *view) {
    host_world_projection_draw(view);
}
