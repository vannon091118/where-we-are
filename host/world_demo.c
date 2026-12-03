/* P4-Beleg: Weltbild bei 20 %, 100 % und 450 %, Klick auf das Lager, gleicher
   Hash vor und nach Kamera/Auswahl. Alle Weltdaten kommen aus dem Kern. */
#include "world_demo.h"
#include "evidence_time.h"
#include "world_view.h"
#include "world_projection.h"
#include "assets.h"
#include "font.h"
#include "live_actions.h"
#include "live_panels.h"
#include "play_flow.h"
#include "playthrough.h"
#include "save_menu.h"
#include "session.h"
#include "view.h"
#include "world.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define WORLD_W 1280
#define WORLD_H 720
#define WORLD_OUT "docs/09-planning/bilder"
#define WORLD_JSON WORLD_OUT "/raylib-p4-world.json"

typedef struct {
    float zoom;
    float center_x;
    float center_y;
    const char *path;
    const char *name;
} world_shot_t;

static bool capture(host_world_view_t *view, simcore_world_t *world,
                    const world_shot_t *shot, host_layout_t layout) {
    host_camera_set(&view->camera, shot->center_x, shot->center_y, shot->zoom);
    for (int frame = 0; frame < 3; ++frame) {
        host_world_view_draw(view, world, HOST_EVIDENCE_SECONDS);
        BeginDrawing();
        ClearBackground(BLACK);
        host_world_view_present(view, layout);
        EndDrawing();
    }
    bool ok = host_export_png(shot->path);
    printf("P4 %s %s\n", shot->name, ok ? shot->path : "BLOCK");
    return ok;
}

static void hex_digest(const uint8_t digest[32], char out[65]) {
    static const char digits[] = "0123456789abcdef";
    for (int i = 0; i < 32; ++i) {
        out[i * 2] = digits[digest[i] >> 4];
        out[i * 2 + 1] = digits[digest[i] & 0x0F];
    }
    out[64] = '\0';
}

static bool write_evidence(const char *before, const char *after,
                           const char *digest,
                           const world_shot_t shots[3], uint32_t selected,
                           Vector2 click_world, Vector2 click_view) {
    /* Binaer schreiben: .gitattributes haelt die Beleg-JSONs auf LF, damit
       Windows und Linux dieselben Bytes erzeugen. */
    FILE *f = fopen(WORLD_JSON, "wb");
    if (!f) return false;
    fprintf(f, "{\n");
    fprintf(f, "  \"slice\": \"P4\",\n");
    fprintf(f, "  \"seed\": 20261128,\n");
    fprintf(f, "  \"hashBefore\": \"%s\",\n", before);
    fprintf(f, "  \"hashAfter\": \"%s\",\n", after);
    fprintf(f, "  \"sameHash\": %s,\n",
            before && after && !strcmp(before, after) ? "true" : "false");
    fprintf(f, "  \"terrainDigest\": \"%s\",\n", digest);
    fprintf(f, "  \"canvas\": \"480x270\",\n  \"window\": \"%dx%d\",\n", WORLD_W, WORLD_H);
    fprintf(f, "  \"scale\": 2,\n  \"clock\": %.2f,\n", (double)HOST_EVIDENCE_SECONDS);
    fprintf(f, "  \"clockSource\": \"HOST_EVIDENCE_SECONDS, kein GetTime\",\n"
               "  \"filters\": \"POINT fuer Welt, Chunks und Figuren\",\n");
    fprintf(f, "  \"chunk\": \"16x16 Felder, 256x256 Texel\",\n");
    host_world_projection_write_json(f, click_world.y);
    fprintf(f, "  \"seam\": \"%s/raylib-t2-seam.png\",\n", WORLD_OUT);
    fprintf(f, "  \"views\": [\n");
    for (int i = 0; i < 3; ++i) {
        fprintf(f, "    {\"name\": \"%s\", \"zoom\": %.2f, "
                   "\"camera\": [%.1f, %.1f], \"path\": \"%s\"}%s\n",
                shots[i].name, shots[i].zoom, shots[i].center_x,
                shots[i].center_y, shots[i].path, i == 2 ? "" : ",");
    }
    fprintf(f, "  ],\n");
    fprintf(f, "  \"click\": {\"world\": [%.1f, %.1f], \"view\": [%.1f, %.1f], \"site\": %u},\n",
            click_world.x, click_world.y, click_view.x, click_view.y, selected);
    fprintf(f, "  \"selection\": \"Anzeigezustand, nicht im Hash\",\n");
    fprintf(f, "  \"dusk\": \"%s/raylib-p4-dusk.png\", \"light\": \"Mittag und Abend\"\n",
            WORLD_OUT);
    fprintf(f, "}\n");
    fclose(f);
    return true;
}

int host_run_world_demo(void) {
    simcore_world_t *world = host_build_world();
    if (!world) return 1;

    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(WORLD_W, WORLD_H, "Where We Are - P4 Weltbild");
    if (!IsWindowReady()) {
        simcore_destroy(world);
        return 1;
    }
    SetWindowMinSize(HOST_VIEW_W, HOST_VIEW_H);
    SetTargetFPS(60);

    static host_assets_t assets;
    if (!host_assets_load(&assets, "build/assets/atlas.bin",
                          "build/assets/atlas.png")) {
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    host_world_view_t view;
    if (!host_world_view_init(&view, &assets)) {
        host_assets_unload(&assets);
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }

    char before[65], after[65];
    if (!host_hash_now(world, before)) {
        host_world_view_unload(&view);
        host_assets_unload(&assets);
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }

    const world_shot_t shots[3] = {
        { HOST_CAMERA_20, 2048.0f, 1280.0f,
          WORLD_OUT "/raylib-p4-world-20.png", "20" },
        { HOST_CAMERA_100, 2064.0f, 1296.0f,
          WORLD_OUT "/raylib-p4-world-100.png", "100" },
        { HOST_CAMERA_450, 2016.0f, 1280.0f,
          WORLD_OUT "/raylib-p4-world-450.png", "450" },
    };
    host_layout_t layout = host_layout_for(WORLD_W, WORLD_H);
    bool ok = true;
    for (int i = 0; i < 3; ++i) {
        if (!capture(&view, world, &shots[i], layout)) ok = false;
    }

    /* T2-Beleg: die Kamera steht auf der Naht; beide Schnittkanten liegen
       uebereinander, die Karte laeuft ohne Kante um. */
    const world_shot_t seam_shot = { HOST_CAMERA_100, 0.0f,
        HOST_WORLD_HEIGHT * 0.5f, WORLD_OUT "/raylib-t2-seam.png", "seam" };
    if (!capture(&view, world, &seam_shot, layout)) ok = false;

    host_camera_set(&view.camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    Vector2 click_world = { 63.0f * 32.0f, 39.0f * 32.0f };
    Vector2 click_view = host_camera_world_to_view(&view.camera,
                                                   click_world.x, click_world.y);
    uint32_t selected = host_world_view_pick(&view, world, click_view);
    printf("P4 Klick Feld 63/39 -> Staette %u\n", selected);
    if (selected != 1) ok = false;
    const world_shot_t selected_shot = {
        HOST_CAMERA_100, 2064.0f, 1296.0f,
        WORLD_OUT "/raylib-p4-select.png", "select"
    };
    if (!capture(&view, world, &selected_shot, layout)) ok = false;
    view.light_phase = 0.05f;
    const world_shot_t dusk_shot = {
        HOST_CAMERA_100, 2064.0f, 1296.0f,
        WORLD_OUT "/raylib-p4-dusk.png", "dusk"
    };
    if (!capture(&view, world, &dusk_shot, layout)) ok = false;
    view.light_phase = 0.5f;

    if (!host_hash_now(world, after)) ok = false;
    bool same = strcmp(before, after) == 0;
    if (!same) ok = false;
    uint8_t raw_digest[32] = { 0 };
    char digest[65] = { 0 };
    if (simcore_get_terrain_digest(world, raw_digest) != SIMCORE_OK) ok = false;
    hex_digest(raw_digest, digest);
    bool json = write_evidence(before, after, digest, shots, selected,
                               click_world, click_view);
    if (!json) ok = false;
    printf("P4 hashBefore=%s\nP4 hashAfter=%s\nP4 sameHash=%s\nP4 digest=%s\n",
           before, after, same ? "true" : "false", digest);

    host_world_view_unload(&view);
    host_assets_unload(&assets);
    CloseWindow();
    simcore_destroy(world);
    return ok ? 0 : 1;
}

/* Interaktiver Raylib-Live-Host für die echte P4-Weltansicht. Die gleiche
   Atlas-/Chunk-Pipeline wie beim Beleg; die Kern-Zeit laeuft in fester Taktung
   ueber den Akkumulator und pausiert bei Fensterverlust. */
int host_run_world_live_flow(void) {
    host_play_flow_enable_test();
    int rc = host_run_world_live();
    return rc || host_play_flow_fehler() ? 1 : 0;
}

int host_run_world_live(void) {
    simcore_world_t *world = host_build_world();
    if (!world) return 1;

    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(WORLD_W, WORLD_H, "Where We Are - Native Live World");
    if (!IsWindowReady()) {
        simcore_destroy(world);
        return 1;
    }
    SetWindowMinSize(HOST_VIEW_W, HOST_VIEW_H);
    SetTargetFPS(60);
    if (!host_font_init()) {
        fprintf(stderr, "BLOCK: Pixel-Operator-Schrift\n");
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }

    static host_assets_t assets;
    if (!host_assets_load(&assets, "build/assets/atlas.bin",
                          "build/assets/atlas.png")) {
        host_font_unload();
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    host_world_view_t view;
    if (!host_world_view_init(&view, &assets)) {
        host_assets_unload(&assets);
        host_font_unload();
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    char m5_hash[65] = { 0 };
    if (!host_m5_reference_hash(m5_hash)) {
        fprintf(stderr, "BLOCK: M5-Referenzhash\n");
        host_world_view_unload(&view);
        host_assets_unload(&assets);
        host_font_unload();
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    snprintf(view.m5_hash, sizeof(view.m5_hash), "%s", m5_hash);
    host_camera_set(&view.camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    view.hud = true;
    host_layout_t layout = host_layout_for(WORLD_W, WORLD_H);
    if (host_playthrough_active()) {
        host_playthrough_day0(world);
        host_world_view_draw(&view, world, 0.0f);
        BeginDrawing(); ClearBackground(BLACK);
        host_world_view_present(&view, layout);
        host_playthrough_capture();
        EndDrawing();
    }
    host_live_actions_t actions; host_live_actions_init(&actions);
    host_save_menu_t save_menu; host_save_menu_init(&save_menu);
    int ticks_done = 0; double tick_accumulator = 0.0;
    host_play_flow_t flow = { 0 }; host_play_flow_init(&flow);
    int rc = 0;

    while (!WindowShouldClose()) {
        if (!host_play_flow_step(&flow, &world, &ticks_done)) break;
        bool focused = host_play_flow_test() || IsWindowFocused();
        if (!flow.paused && !host_live_advance(world, &ticks_done, &tick_accumulator,
                               focused ? (host_play_flow_test() ? 0.1 : (double)GetFrameTime()) : 0.0,
                               !focused)) {
            fprintf(stderr, "BLOCK: simcore_tick\n");
            rc = 1;
            break;
        }
        if (focused) {
            /* F5 oeffnet das Save-Menue und konsumiert dessen Tasten; sonst
               gilt die gemeinsame Weltansicht-Eingabe. */
            bool menu_key = host_save_menu_key(&save_menu, world, &ticks_done);
            if (!menu_key) host_world_view_input(&view, layout);
            Vector2 virtual_mouse = { 0, 0 }; if (host_screen_to_virtual(host_input_mouse(), layout, &virtual_mouse)) {
                host_live_actions_hover(&actions, world, &view.camera,
                                        virtual_mouse);
                if (!menu_key && host_input_mouse_pressed(MOUSE_BUTTON_LEFT)
                    && !host_live_panels_click(&actions, world, virtual_mouse)) {
                    host_live_actions_click(&actions, world, &view.camera,
                                            virtual_mouse);
                    view.selected_site =
                        actions.selection.kind == HOST_SELECT_SITE
                            ? actions.selection.id : 0;
                }
            }
            bool panel_key = !menu_key && host_live_panels_key(&actions, world);
            if (!panel_key && !menu_key && (host_input_mouse_pressed(MOUSE_BUTTON_RIGHT)
                || host_input_key(KEY_ESCAPE))) {
                host_live_actions_cancel(&actions);
                if (host_input_key(KEY_ESCAPE)) break;
            }
        }

        host_world_view_draw(&view, world, (float)GetTime());
        BeginTextureMode(view.target);
        host_live_actions_draw(&view, world, &actions);
        host_live_panels_draw(&view, world, &actions);
        if (save_menu.open) host_save_menu_draw(&save_menu);
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        host_world_view_present(&view, layout); host_playthrough_capture();
        EndDrawing();
    }

    host_world_view_unload(&view);
    host_assets_unload(&assets);
    host_font_unload();
    CloseWindow();
    simcore_destroy(world);
    return rc;
}
