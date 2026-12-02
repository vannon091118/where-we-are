#ifndef HOST_WORLD_VIEW_H_INCLUDED
#define HOST_WORLD_VIEW_H_INCLUDED

#include "raylib.h"
#include "simcore.h"
#include "assets.h"
#include "camera.h"
#include "host_input.h"

#include <stdbool.h>
#include <stdint.h>

/* Die Region wird in 16x16-Feld-Chunks gebacken (512x512 Weltpunkte). Jeder
   Chunk ist 256x256 Texel gross: ein Feld = 16 Texel, bei 100 % = 16 vpx.
   Sichtbare Chunks werden gezeichnet, unsichtbare kosten nichts. */
#define HOST_CHUNK_FIELDS 16
#define HOST_CHUNK_TEXELS (HOST_CHUNK_FIELDS * 16)
#define HOST_CHUNK_COLS 8
#define HOST_CHUNK_ROWS 5

typedef struct {
    const host_assets_t *assets;
    host_clips_t clips;
    RenderTexture2D target;
    RenderTexture2D chunks[HOST_CHUNK_ROWS][HOST_CHUNK_COLS];
    bool chunk_ready[HOST_CHUNK_ROWS][HOST_CHUNK_COLS];
    host_camera_t camera;
    float light_phase;      /* 0 Mitternacht, 0.5 Mittag; reine Anzeige */
    bool hud;               /* Tick-, Zoom- und Auswahlzeile; reine Anzeige */
    uint32_t selected_site; /* 0 keine; Anzeigezustand, nicht im Hash */
    const simcore_world_t *site_cache_world;
    uint32_t site_cache_ids[SIMCORE_MAX_SITES];
    uint32_t site_cache_count;
    bool site_cache_valid;
    char m5_hash[65];       /* fester M5.0-Referenzhash; reine Anzeige */
    uint32_t roof_suppressed; /* M5.3: Figuren unter solidem Fern-Dach */
    bool roofs_after_actors;  /* M5.3: Zeichenreihenfolge, reine Anzeige */
    uint32_t agents_visible;  /* M6.5: Agenten im Sichtfeld */
    uint32_t agents_drawn;    /* M6.5: tatsächlich gezeichnete Agenten */
    int32_t agent_lod_stride; /* M6.5: 1, 2 oder 8 */
} host_world_view_t;

bool host_world_view_init(host_world_view_t *view, const host_assets_t *assets);
void host_world_view_unload(host_world_view_t *view);

/* Zeichnet die Welt in den 480x270-Puffer. Vor dem Praesentieren aufrufen. */
void host_world_view_draw(host_world_view_t *view, simcore_world_t *world,
                          float elapsed_seconds);

void host_world_view_present(const host_world_view_t *view, host_layout_t layout);

/* Klick in virtuellen Pixeln. Liefert die Staette oder 0; setzt die Auswahl. */
uint32_t host_world_view_pick(host_world_view_t *view, simcore_world_t *world,
                              Vector2 view_point);

/* Mausrad-Zoom um den Zeiger und Tastatur-Pan. Das Layout rechnet den
   Bildschirmpunkt auf virtuelle Pixel um; der Host haelt nur Anzeigezustand. */
void host_world_view_input(host_world_view_t *view, host_layout_t layout);

#endif /* HOST_WORLD_VIEW_H_INCLUDED */
