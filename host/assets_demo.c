/* P1-Beleg: der Host liest nur atlas.bin und atlas.png, zeichnet Baum,
   Menschenlauf und Raumkachel bei 2x und exportiert das Fenster. */
#include "assets.h"
#include "assets_demo.h"
#include "evidence_time.h"
#include "view.h"

#include <stdio.h>
#include <string.h>

#define DEMO_W 960
#define DEMO_H 540
#define DEMO_PNG "docs/09-planning/bilder/raylib-p1-assets.png"
#define DEMO_JSON "docs/09-planning/bilder/raylib-p1-assets.json"
#define DEMO_ANIM_PNG "docs/09-planning/bilder/raylib-visual-foundation-anim.png"

static void draw_ground(const host_assets_t *assets) {
    const host_asset_t *grass = host_asset_find(assets, "grass");
    const host_asset_t *tuft = host_asset_find(assets, "grass-tuft");
    const host_asset_t *dry = host_asset_find(assets, "grass-dry");
    if (!grass || !tuft || !dry) return;
    for (int row = 0; row < 17; ++row) {
        for (int col = 0; col < 30; ++col) {
            const host_asset_t *tile = grass;
            if ((row * 30 + col) % 11 == 3) tile = tuft;
            else if ((row * 30 + col) % 17 == 7) tile = dry;
            host_asset_draw(assets, tile, 0, (float)(col * 16), (float)(row * 16), 1, WHITE);
        }
    }
}

static void draw_room(const host_assets_t *assets, int x, int y) {
    const host_asset_t *floor = host_asset_find(assets, "raum-boden");
    const host_asset_t *north = host_asset_find(assets, "raum-wand-n");
    const host_asset_t *south = host_asset_find(assets, "raum-wand-s");
    const host_asset_t *west = host_asset_find(assets, "raum-wand-w");
    const host_asset_t *east = host_asset_find(assets, "raum-wand-e");
    if (!floor || !north || !south || !west || !east) return;
    for (int row = 0; row < 3; ++row) {
        for (int col = 0; col < 4; ++col) {
            host_asset_draw(assets, floor, 0, (float)(x + col * 16), (float)(y + row * 16), 1, WHITE);
        }
    }
    for (int col = 0; col < 4; ++col) {
        host_asset_draw(assets, north, 0, (float)(x + col * 16), (float)(y - 16), 1, WHITE);
        host_asset_draw(assets, south, 0, (float)(x + col * 16), (float)(y + 48), 1, WHITE);
    }
    for (int row = 0; row < 3; ++row) {
        host_asset_draw(assets, west, 0, (float)(x - 16), (float)(y + row * 16), 1, WHITE);
        host_asset_draw(assets, east, 0, (float)(x + 64), (float)(y + row * 16), 1, WHITE);
    }
}

static void draw_world(const host_assets_t *assets) {
    const host_asset_t *tree = host_asset_find(assets, "tree");
    const host_asset_t *pine = host_asset_find(assets, "tree-pine");
    const host_asset_t *human = host_asset_find(assets, "human-worker-walk");
    const host_asset_t *tent = host_asset_find(assets, "store-tent");
    const host_asset_t *firepit = host_asset_find(assets, "firepit");
    const host_asset_t *field = host_asset_find(assets, "field");
    if (tree) host_asset_draw_shadow(assets, tree, 0, 120, 206, 1);
    if (pine) host_asset_draw_shadow(assets, pine, 0, 390, 190, 1);
    if (human) host_asset_draw_shadow(assets, human, 0, 180, 206, 1);
    if (tent) host_asset_draw_shadow(assets, tent, 0, 280, 206, 1);
    if (firepit) host_asset_draw_shadow(assets, firepit, 0, 340, 206, 1);
    if (field) host_asset_draw(assets, field, 0, 350, 120, 1, WHITE);
    if (tree) host_asset_draw_foot(assets, tree, 0, 120, 206, 1, WHITE);
    if (pine) host_asset_draw_foot(assets, pine, 0, 390, 190, 1, WHITE);
    if (human) host_asset_draw_foot(assets, human, 0, 180, 206, 1, WHITE);
    if (tent) host_asset_draw_foot(assets, tent, 0, 280, 206, 1, WHITE);
    if (firepit) host_asset_draw_foot(assets, firepit, 0, 340, 206, 1, WHITE);
    draw_room(assets, 48, 48);
}

static void draw_tile_samples(const host_assets_t *assets, float elapsed) {
    const host_asset_t *shallow = host_asset_find(assets, "water-shallow");
    const host_asset_t *deep = host_asset_find(assets, "water-deep");
    const host_asset_t *glint = host_asset_find(assets, "water-glint");
    const host_asset_t *grass = host_asset_find(assets, "grass");
    const host_asset_t *wildflower = host_asset_find(assets, "grass-wildflower");
    const host_asset_t *wind = host_asset_find(assets, "grass-wind");
    const host_asset_t *forest = host_asset_find(assets, "forest-floor-roots");
    const host_asset_t *sand = host_asset_find(assets, "sand-pebbles");
    const int left = 286;
    const int top = 150;

    /* Wasserframes und Reflexe laufen unabhängig vom statischen Bodensample. */
    for (int col = 0; col < 12; ++col) {
        const host_asset_t *water = col < 6 ? shallow : deep;
        if (!water) continue;
        int frame = host_asset_frame(water, elapsed + (float)col * 0.13f);
        host_asset_draw(assets, water, frame, (float)(left + col * 16),
                        (float)top, 1, WHITE);
        if (glint && col % 3 == 1) {
            int shimmer = host_asset_frame(glint, elapsed + (float)col * 0.13f);
            host_asset_draw(assets, glint, shimmer,
                            (float)(left + col * 16), (float)top, 1, WHITE);
        }
    }

    /* Statische Muster plus ein bewegtes Gras-Overlay zeigen die Schichtung. */
    const host_asset_t *ground[] = { grass, wildflower, forest, sand };
    for (int col = 0; col < 12; ++col) {
        const host_asset_t *tile = ground[col % 4];
        if (!tile) continue;
        int x = left + col * 16;
        int y = top + 18;
        host_asset_draw(assets, tile, 0, (float)x, (float)y, 1, WHITE);
        if (wind && (col % 3 == 0)) {
            int sway = host_asset_frame(wind, elapsed + (float)col * 0.17f);
            host_asset_draw(assets, wind, sway, (float)x, (float)y, 1, WHITE);
        }
    }
}
static bool write_evidence(const host_assets_t *assets) {
    FILE *file = fopen(DEMO_JSON, "wb");
    if (!file) return false;
    fprintf(file, "{\n");
    fprintf(file, "  \"slice\": \"P1\",\n");
    fprintf(file, "  \"window\": [%d, %d],\n", DEMO_W, DEMO_H);
    fprintf(file, "  \"target\": [%d, %d],\n", HOST_VIEW_W, HOST_VIEW_H);
    fprintf(file, "  \"scale\": 2,\n");
    fprintf(file, "  \"clock\": [%.2f, %.2f],\n", (double)HOST_EVIDENCE_SECONDS,
            (double)HOST_EVIDENCE_ANIM_SECONDS);
    fprintf(file, "  \"atlas\": \"build/assets/atlas.png\",\n");
    fprintf(file, "  \"index\": \"build/assets/atlas.bin\",\n");
    fprintf(file, "  \"drawings\": %d,\n", assets->count);
    fprintf(file, "  \"proof\": [\"tree\", \"human-worker-walk\", \"raum-boden\", \"store-tent\", \"firepit\", \"field\", \"grass-wildflower\", \"forest-floor-roots\", \"sand-pebbles\"],\n");
    fprintf(file, "  \"animated\": [\"water-shallow\", \"water-deep\", \"water-glint\", \"grass-wind\"],\n");
    fprintf(file, "  \"animationCapture\": \"docs/09-planning/bilder/raylib-visual-foundation-anim.png\"\n");
    fprintf(file, "}\n");
    fclose(file);
    return true;
}

int host_run_asset_demo(void) {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(DEMO_W, DEMO_H, "Where We Are - P1 Assets");
    if (!IsWindowReady()) {
        fprintf(stderr, "BLOCK: Fenster\n");
        return 1;
    }
    SetTargetFPS(60);
    RenderTexture2D target = LoadRenderTexture(HOST_VIEW_W, HOST_VIEW_H);
    if (target.texture.id == 0) {
        fprintf(stderr, "BLOCK: 480x270-Renderpuffer\n");
        CloseWindow();
        return 1;
    }
    SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);

    static host_assets_t assets;
    if (!host_assets_load(&assets, "build/assets/atlas.bin", "build/assets/atlas.png")) {
        UnloadRenderTexture(target);
        CloseWindow();
        return 1;
    }
    const char *required[] = {
        "tree", "human-worker-walk", "raum-boden", "store-tent", "firepit", "field",
        "water-shallow", "water-deep", "grass-wildflower", "forest-floor-roots",
        "sand-pebbles", "grass-wind", "water-glint"
    };
    for (size_t index = 0; index < sizeof(required) / sizeof(required[0]); ++index) {
        if (!host_asset_find(&assets, required[index])) {
            fprintf(stderr, "BLOCK: Atlaszeichnung fehlt: %s\n", required[index]);
            host_assets_unload(&assets);
            UnloadRenderTexture(target);
            CloseWindow();
            return 1;
        }
    }

    const char *captures[] = {DEMO_PNG, DEMO_ANIM_PNG};
    bool png_ok = true;
    for (int capture = 0; capture < 2; ++capture) {
        float elapsed = capture == 0 ? HOST_EVIDENCE_SECONDS
                                     : HOST_EVIDENCE_ANIM_SECONDS;
        /* Drei Frames wie in --world/--hud: der erste Frame nach InitWindow
           liegt sonst vor dem ersten Present und LoadImageFromScreen liest
           ein leeres Bild. Die Zeit bleibt fest, die Frames sind gleich. */
        for (int frame = 0; frame < 3; ++frame) {
            BeginTextureMode(target);
            ClearBackground((Color){18, 24, 28, 255});
            draw_ground(&assets);
            draw_world(&assets);
            draw_tile_samples(&assets, elapsed);
            EndTextureMode();

            BeginDrawing();
            ClearBackground(BLACK);
            host_present(target, host_layout_for(DEMO_W, DEMO_H));
            EndDrawing();
        }

        if (!host_export_png(captures[capture])) png_ok = false;
        else printf("PNG: %s\n", captures[capture]);
    }
    bool json_ok = write_evidence(&assets);
    if (json_ok) printf("JSON: %s\n", DEMO_JSON);
    printf("Atlas: %d Zeichnungen, %dx%d\n", assets.count,
           assets.texture.width, assets.texture.height);

    host_assets_unload(&assets);
    UnloadRenderTexture(target);
    CloseWindow();
    return png_ok && json_ok ? 0 : 1;
}
