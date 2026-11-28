/* M3.1 / S0: Grundzustand in drei Auflösungen. Kein Command, kein Tick. */
#include "raylib.h"
#include "simcore.h"
#include "generated_content.h"
#include "demo.h"
#include "session.h"
#include "state_dump.h"
#include "ui_dump.h"
#include "view.h"

#include <stdbool.h>
#include <stdio.h>

#define HOST_OUT "docs/09-planning/bilder"
#define HOST_RUN HOST_OUT "/raylib-m3.1-s0-run.json"
#define HOST_STATE HOST_OUT "/raylib-m3.1-s0-state.json"
#define HOST_SHOT_COUNT 3

typedef struct {
    int width;
    int height;
    const char *png;
    const char *ui;
    char pixel_sha[65];
    int scale;
    int offset_x;
    int offset_y;
    int viewport_w;
    int viewport_h;
} shot_t;

static shot_t shots[HOST_SHOT_COUNT] = {
    { 960, 540, HOST_OUT "/raylib-m3.1-s0-960x540.png",
      HOST_OUT "/raylib-m3.1-s0-960x540-ui.json", "", 0, 0, 0, 0, 0 },
    { 1280, 720, HOST_OUT "/raylib-m3.1-s0-1280x720.png",
      HOST_OUT "/raylib-m3.1-s0-1280x720-ui.json", "", 0, 0, 0, 0, 0 },
    { 1920, 1080, HOST_OUT "/raylib-m3.1-s0-1920x1080.png",
      HOST_OUT "/raylib-m3.1-s0-1920x1080-ui.json", "", 0, 0, 0, 0, 0 },
};

static bool write_run(const char *hash) {
    FILE *f = fopen(HOST_RUN, "wb");
    if (!f) return false;
    fprintf(f,
            "{\n  \"sequence\": \"S0\",\n  \"seed\": %llu,\n"
            "  \"tick\": 0,\n  \"day\": 0,\n  \"commands\": [],\n"
            "  \"hash\": \"%s\",\n  \"renderTarget\": \"480x270\",\n"
            "  \"font\": [\"PixelOperator8.ttf:8\", \"PixelOperator.ttf:16\"],\n"
            "  \"build\": {\"raylib\": \"%s\", \"graphics\": \"OpenGL 2.1\", "
            "\"environment\": \"Windows desktop, w64devkit\"},\n"
            "  \"state\": \"%s\",\n  \"sequenceFile\": \"host/m3_1_commands.txt\",\n"
            "  \"shots\": [\n",
            (unsigned long long)HOST_SEED, hash, RAYLIB_VERSION, HOST_STATE);
    for (int i = 0; i < HOST_SHOT_COUNT; ++i) {
        const shot_t *s = &shots[i];
        if (i) fputs(",\n", f);
        fprintf(f,
                "    {\"file\": \"%s\", \"ui\": \"%s\", \"width\": %d, "
                "\"height\": %d, \"scale\": %d, \"offset\": [%d, %d], "
                "\"viewport\": \"%dx%d\", \"pixelSha\": \"%s\"}",
                s->png, s->ui, s->width, s->height, s->scale,
                s->offset_x, s->offset_y, s->viewport_w, s->viewport_h,
                s->pixel_sha);
    }
    fputs("\n  ]\n}\n", f);
    fclose(f);
    return true;
}

int host_run_demo(simcore_world_t *world, RenderTexture2D target) {
    char start[65];
    if (!host_hash_now(world, start)) return 1;
    const host_selection_t none = { HOST_SELECT_NONE, 0 };
    for (int i = 0; i < HOST_SHOT_COUNT; ++i) {
        shot_t *s = &shots[i];
        host_layout_t layout = host_layout_for(s->width, s->height);
        s->scale = layout.scale;
        s->offset_x = layout.x;
        s->offset_y = layout.y;
        s->viewport_w = layout.width;
        s->viewport_h = layout.height;
        if (!host_capture(target, world, 0, &none, start, start,
                          "S0 · Grundzustand", layout, NULL, "S0", s->png,
                          s->pixel_sha)) {
            fprintf(stderr, "BLOCK: PNG %s\n", s->png);
            return 1;
        }
        if (!s->pixel_sha[0] || !host_ui_dump_write(s->ui, 0, start, layout)) {
            fprintf(stderr, "BLOCK: UI-Dump %s\n", s->ui);
            return 1;
        }
    }
    if (!write_run(start)) return 1;
    if (!host_write_state_json(HOST_STATE, world, start)) return 1;
    printf("M3.1 S0 hash=%s\n", start);
    for (int i = 0; i < HOST_SHOT_COUNT; ++i) {
        printf("M3.1 %dx%d scale=%d offset=%d,%d pixel=%s\n",
               shots[i].width, shots[i].height, shots[i].scale,
               shots[i].offset_x, shots[i].offset_y, shots[i].pixel_sha);
    }
    return 0;
}
