/* M2-Host: 480x270-Renderpuffer, ganzzahlig skaliert, bedienbar.

   Der Host liest Content-Daten und Kern-Views. Ticks, Auswahl und Hash laufen
   ausschliesslich ueber simcore_*. `--demo` spielt dieselbe Klickfolge wie
   die Maussteuerung und schreibt den M2-Beleg. */
#include "raylib.h"
#include "simcore.h"
#include "generated_content.h"
#include "view.h"
#include "world.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define HOST_MKDIR(path) _mkdir(path)
#else
#define HOST_MKDIR(path) mkdir(path, 0777)
#endif

#define HOST_WIDTH 1280
#define HOST_HEIGHT 720
#define HOST_OUT "docs/09-planning/bilder"
#define HOST_SHOT_SCALED HOST_OUT "/raylib-m2-scaled.png"
#define HOST_SHOT_INTERACTION HOST_OUT "/raylib-m2-interaction.png"
#define HOST_RUN HOST_OUT "/raylib-m2-run.json"
#define HOST_CLICKS 3

typedef struct {
    float virtual_x, virtual_y;
    float screen_x, screen_y;
} click_record_t;

static bool ensure_dir(const char *path) {
    if (DirectoryExists(path)) return true;
    return HOST_MKDIR(path) == 0;
}

static void hash_hex(const uint8_t hash[32], char out[65]) {
    for (int i = 0; i < 32; ++i) snprintf(out + i * 2, 3, "%02x", hash[i]);
    out[64] = 0;
}

static bool hash_now(simcore_world_t *world, char out[65]) {
    uint8_t raw[32];
    if (simcore_get_hash(world, raw) != SIMCORE_OK) return false;
    hash_hex(raw, out);
    return true;
}

static bool advance_ticks(simcore_world_t *world, int *ticks_done, int count) {
    for (int i = 0; i < count; ++i) {
        if (simcore_tick(world, 1) != SIMCORE_OK) return false;
        (*ticks_done)++;
    }
    return true;
}

static bool select_citizen(simcore_world_t *world, uint32_t citizen) {
    simcore_command_t_payload select = { SIMCORE_CMD_SELECT, citizen, 0, 0, 0 };
    return simcore_dispatch(world, &select) == SIMCORE_OK;
}

static bool handle_virtual_click(simcore_world_t *world, int *ticks_done,
                                 Vector2 point) {
    if (host_hit_step1(point)) return advance_ticks(world, ticks_done, 1);
    if (host_hit_step12(point)) return advance_ticks(world, ticks_done,
                                                     HOST_M2_STEP);
    uint32_t citizen = 0;
    if (host_hit_citizen(point, &citizen)) return select_citizen(world, citizen);
    return false;
}

static bool handle_screen_click(simcore_world_t *world, int *ticks_done,
                                Vector2 screen, host_layout_t layout) {
    Vector2 point = { 0 };
    if (!host_screen_to_virtual(screen, layout, &point)) return false;
    return handle_virtual_click(world, ticks_done, point);
}

static bool click_virtual(simcore_world_t *world, int *ticks_done,
                          host_layout_t layout, Vector2 point,
                          click_record_t *record) {
    Vector2 screen = {
        (float)layout.x + point.x * (float)layout.scale
            + (float)layout.scale / 2.0f,
        (float)layout.y + point.y * (float)layout.scale
            + (float)layout.scale / 2.0f
    };
    if (record) {
        record->virtual_x = point.x;
        record->virtual_y = point.y;
        record->screen_x = screen.x;
        record->screen_y = screen.y;
    }
    return handle_screen_click(world, ticks_done, screen, layout);
}

static void render_frame(RenderTexture2D target, simcore_world_t *world,
                         int ticks_done, uint32_t selected, const char *start,
                         const char *current, host_layout_t layout) {
    BeginTextureMode(target);
    host_draw_scene(world, ticks_done, selected, start, current, layout);
    EndTextureMode();
    BeginDrawing();
    host_present(target, layout);
    EndDrawing();
}

static bool capture(RenderTexture2D target, simcore_world_t *world,
                    int ticks_done, uint32_t selected, const char *start,
                    const char *current, host_layout_t layout,
                    const char *path) {
    for (int frame = 0; frame < 3; ++frame) {
        render_frame(target, world, ticks_done, selected, start, current, layout);
    }
    return host_export_png(path);
}

static bool write_run_json(simcore_world_t *world, int ticks_done,
                           const char *start_hash, const char *mid_hash,
                           const char *end_hash, uint32_t selected,
                           const click_record_t clicks[HOST_CLICKS],
                           host_layout_t layout) {
    int64_t end_tick = 0;
    int64_t end_day = 0;
    uint32_t citizens = 0;
    uint32_t sites = 0;
    simcore_get_tick(world, &end_tick);
    simcore_get_day(world, &end_day);
    simcore_get_citizen_count(world, &citizens);
    simcore_get_site_count(world, &sites);
    simcore_status_view_t status = { 0 };
    simcore_get_status(world, &status);
    FILE *f = fopen(HOST_RUN, "wb");
    if (!f) {
        fprintf(stderr, "BLOCK: run.json nicht schreibbar\n");
        return false;
    }
    fprintf(f,
            "{\n"
            "  \"sequence\": \"M2\",\n"
            "  \"seed\": %llu,\n"
            "  \"ticks\": %d,\n"
            "  \"startTick\": 0,\n"
            "  \"endTick\": %lld,\n"
            "  \"startDay\": 0,\n"
            "  \"endDay\": %lld,\n"
            "  \"citizens\": %u,\n"
            "  \"siteCount\": %u,\n"
            "  \"selected\": %u,\n"
            "  \"gameOver\": %d,\n"
            "  \"startHash\": \"%s\",\n"
            "  \"midHash\": \"%s\",\n"
            "  \"endHash\": \"%s\",\n"
            "  \"sequenceFile\": \"host/m2_commands.txt\",\n"
            "  \"screenshotScaled\": \"%s\",\n"
            "  \"screenshotInteraction\": \"%s\",\n"
            "  \"renderTarget\": \"480x270\",\n"
            "  \"window\": \"%dx%d\",\n"
            "  \"scale\": %d,\n"
            "  \"offsetX\": %d,\n"
            "  \"offsetY\": %d,\n"
            "  \"viewport\": \"%dx%d\",\n"
            "  \"clicks\": [\n"
            "    {\"target\": \"+12 Ticks\", \"virtual\": [%.1f, %.1f], "
            "\"screen\": [%.1f, %.1f]},\n"
            "    {\"target\": \"P2\", \"virtual\": [%.1f, %.1f], "
            "\"screen\": [%.1f, %.1f]},\n"
            "    {\"target\": \"+12 Ticks\", \"virtual\": [%.1f, %.1f], "
            "\"screen\": [%.1f, %.1f]}\n"
            "  ],\n"
            "  \"ui\": \"480x270 virtual; point scaling; letterbox ignored for mouse\"\n"
            "}\n",
            (unsigned long long)HOST_SEED, ticks_done, (long long)end_tick,
            (long long)end_day, citizens, sites, selected, status.game_over,
            start_hash, mid_hash, end_hash, HOST_SHOT_SCALED,
            HOST_SHOT_INTERACTION,
            layout.screen_w, layout.screen_h, layout.scale, layout.x, layout.y,
            layout.width, layout.height,
            clicks[0].virtual_x, clicks[0].virtual_y,
            clicks[0].screen_x, clicks[0].screen_y,
            clicks[1].virtual_x, clicks[1].virtual_y,
            clicks[1].screen_x, clicks[1].screen_y,
            clicks[2].virtual_x, clicks[2].virtual_y,
            clicks[2].screen_x, clicks[2].screen_y);
    fclose(f);
    return true;
}

static int run_demo(simcore_world_t *world, RenderTexture2D target,
                    host_layout_t layout) {
    int ticks_done = 0;
    uint32_t selected = 0;
    char start[65], mid[65], end[65], current[65];
    if (!hash_now(world, start)) return 1;
    snprintf(current, sizeof(current), "%s", start);
    if (!capture(target, world, ticks_done, selected, start, current, layout,
                 HOST_SHOT_SCALED)) {
        fprintf(stderr, "BLOCK: M2-Skalierungs-PNG\n");
        return 1;
    }

    click_record_t clicks[HOST_CLICKS] = { 0 };
    if (!click_virtual(world, &ticks_done, layout, host_step12_center(),
                       &clicks[0])) {
        fprintf(stderr, "BLOCK: Klick +12 wurde nicht erkannt\n");
        return 1;
    }
    if (!hash_now(world, mid)) return 1;
    snprintf(current, sizeof(current), "%s", mid);
    if (!click_virtual(world, &ticks_done, layout, host_citizen_center(2),
                       &clicks[1])) {
        fprintf(stderr, "BLOCK: Klick P2 wurde nicht erkannt\n");
        return 1;
    }
    simcore_get_selected_citizen(world, &selected);
    if (!click_virtual(world, &ticks_done, layout, host_step12_center(),
                       &clicks[2])) {
        fprintf(stderr, "BLOCK: zweiter Klick +12 wurde nicht erkannt\n");
        return 1;
    }
    if (ticks_done != HOST_M2_TICKS || selected != 2) {
        fprintf(stderr, "BLOCK: M2-Eingabesequenz unvollstaendig\n");
        return 1;
    }
    if (!hash_now(world, end)) return 1;
    snprintf(current, sizeof(current), "%s", end);
    if (!capture(target, world, ticks_done, selected, start, current, layout,
                 HOST_SHOT_INTERACTION)) {
        fprintf(stderr, "BLOCK: M2-Interaktions-PNG\n");
        return 1;
    }
    if (!write_run_json(world, ticks_done, start, mid, end, selected, clicks,
                        layout)) {
        return 1;
    }
    printf("M2 startHash=%s\nM2 midHash=%s\nM2 endHash=%s\n"
           "M2 ticks=%d selected=%u scale=%d viewport=%dx%d offset=%d,%d\n",
           start, mid, end, ticks_done, selected, layout.scale, layout.width,
           layout.height, layout.x, layout.y);
    return 0;
}

int main(int argc, char **argv) {
    bool demo = argc > 1 && strcmp(argv[1], "--demo") == 0;
    if (!ensure_dir("docs") || !ensure_dir("docs/09-planning")
        || !ensure_dir(HOST_OUT)) {
        fprintf(stderr, "BLOCK: Ausgabeverzeichnis\n");
        return 1;
    }
    simcore_world_t *world = host_build_world();
    if (!world) return 1;

    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(HOST_WIDTH, HOST_HEIGHT, "Where We Are - M2 Host");
    if (!IsWindowReady()) {
        fprintf(stderr, "BLOCK: Fenster\n");
        simcore_destroy(world);
        return 1;
    }
    SetWindowMinSize(HOST_VIEW_W, HOST_VIEW_H);
    SetTargetFPS(60);
    RenderTexture2D target = LoadRenderTexture(HOST_VIEW_W, HOST_VIEW_H);
    if (target.texture.id == 0) {
        fprintf(stderr, "BLOCK: 480x270-Renderpuffer\n");
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);

    if (demo) {
        int rc = run_demo(world, target, host_layout_for(GetScreenWidth(),
                                                         GetScreenHeight()));
        UnloadRenderTexture(target);
        CloseWindow();
        simcore_destroy(world);
        return rc;
    }

    int ticks_done = 0;
    uint32_t selected = 0;
    char start[65], current[65];
    if (!hash_now(world, start)) {
        UnloadRenderTexture(target);
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    snprintf(current, sizeof(current), "%s", start);
    while (!WindowShouldClose()) {
        host_layout_t layout = host_layout_for(GetScreenWidth(), GetScreenHeight());
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            if (handle_screen_click(world, &ticks_done, GetMousePosition(),
                                    layout)) {
                hash_now(world, current);
            }
        }
        if (IsKeyPressed(KEY_SPACE)) {
            advance_ticks(world, &ticks_done, 1);
            hash_now(world, current);
        }
        if (IsKeyPressed(KEY_RIGHT)) {
            advance_ticks(world, &ticks_done, HOST_M2_STEP);
            hash_now(world, current);
        }
        for (int id = 1; id <= 5; ++id) {
            if (IsKeyPressed(KEY_ONE + id - 1)) select_citizen(world, (uint32_t)id);
        }
        simcore_get_selected_citizen(world, &selected);
        render_frame(target, world, ticks_done, selected, start, current, layout);
    }
    UnloadRenderTexture(target);
    CloseWindow();
    simcore_destroy(world);
    return 0;
}
