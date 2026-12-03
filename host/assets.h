#ifndef HOST_ASSETS_H_INCLUDED
#define HOST_ASSETS_H_INCLUDED

#include "raylib.h"
#include "animation_clips.h"

#include <stdbool.h>
#include <stdint.h>

#define HOST_ASSET_MAX 256
#define HOST_ASSET_FRAMES 16
#define HOST_ASSET_ID 40

typedef struct {
    char id[HOST_ASSET_ID];
    int32_t x;
    int32_t y;
    int32_t w;
    int32_t h;
    int32_t frame_w;
    int32_t frame_h;
    int32_t frame_count;
    int32_t anchor_x;
    int32_t anchor_y;
    int32_t durations[HOST_ASSET_FRAMES];
} host_asset_t;

typedef struct {
    Texture2D texture;
    int count;
    host_asset_t items[HOST_ASSET_MAX];
} host_assets_t;

bool host_assets_load(host_assets_t *assets, const char *index_path, const char *texture_path);
void host_assets_unload(host_assets_t *assets);
const host_asset_t *host_asset_find(const host_assets_t *assets, const char *id);
int host_asset_frame(const host_asset_t *asset, float elapsed_seconds);

/* Clip-Registry aus dem erzeugten Content; kein zweiter JSON-Parser im Host. */
void host_clips_from_content(host_clips_t *clips);
const host_clip_t *host_clip_find(const host_clips_t *clips, const char *action,
                                  const char *direction);
int host_clip_frame(const host_clip_t *clip, float elapsed_seconds);

/* Zeichnet den Frame oben links bei (x, y); scale ist ganzzahlig. */
void host_asset_draw(const host_assets_t *assets, const host_asset_t *asset,
                     int frame, float x, float y, int scale, Color tint);

/* Fuer die Weltkamera: derselbe Pfad mit gebrochenem Massstab. */
void host_asset_draw_f(const host_assets_t *assets, const host_asset_t *asset,
                       int frame, float x, float y, float scale, Color tint);
/* Getrennte Achsen fuer die Ovalprojektion: Breite folgt dem Breitengrad. */
void host_asset_draw_f_scaled(const host_assets_t *assets, const host_asset_t *asset,
                              int frame, float x, float y, float scale_x,
                              float scale_y, Color tint);
void host_asset_draw_foot_f(const host_assets_t *assets, const host_asset_t *asset,
                            int frame, float foot_x, float foot_y, float scale,
                            Color tint);

/* Zeichnet den Frame mit dem Fußpunkt bei (foot_x, foot_y). */
void host_asset_draw_foot(const host_assets_t *assets, const host_asset_t *asset,
                          int frame, float foot_x, float foot_y, int scale, Color tint);

/* Schatten derselben Zeichnung, leicht versetzt und abgedunkelt. */
void host_asset_draw_shadow(const host_assets_t *assets, const host_asset_t *asset,
                            int frame, float foot_x, float foot_y, int scale);
void host_asset_draw_shadow_f(const host_assets_t *assets, const host_asset_t *asset,
                              int frame, float foot_x, float foot_y, float scale);

#endif /* HOST_ASSETS_H_INCLUDED */
