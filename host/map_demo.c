/* P2-Beleg: die ganze Region bei 20 %. Ein Feld ist 32 Weltpunkte; bei
   3,2 virtuellen Pixeln je Feld ist ein virtueller Pixel 10 Weltpunkte.
   Die Karte kommt aus dem Kern, nicht aus einer zweiten Erzeugung. */
#include "map_demo.h"
#include "view.h"
#include "simcore.h"

#include <stdio.h>
#include <string.h>

#define MAP_W 960
#define MAP_H 540
#define MAP_PNG "docs/09-planning/bilder/raylib-p2-map.png"
#define MAP_JSON "docs/09-planning/bilder/raylib-p2-map.json"
#define FIELD_SCALE 3.2f

static const Color FIELD_COLOR[SIMCORE_FIELD_COUNT] = {
    {106, 120, 60, 255},   /* Gras */
    {124, 146, 70, 255},   /* Gras, Büschel */
    {158, 170, 100, 255},  /* Trockengras */
    {52, 80, 38, 255},     /* Waldboden */
    {210, 188, 140, 255},  /* Sand */
    {42, 82, 74, 255},     /* flaches Wasser */
    {16, 40, 38, 255},     /* tiefes Wasser */
    {106, 114, 108, 255},  /* Berg */
    {178, 182, 172, 255},  /* Klippe N */
    {178, 182, 172, 255},  /* Klippe E */
    {178, 182, 172, 255},  /* Klippe S */
    {178, 182, 172, 255},  /* Klippe W */
    {210, 188, 140, 255},  /* Ufer N */
    {210, 188, 140, 255},  /* Ufer E */
    {210, 188, 140, 255},  /* Ufer S */
    {210, 188, 140, 255},  /* Ufer W */
    {124, 146, 70, 255},   /* freier Boden */
    {122, 82, 52, 255},    /* fruchtbarer Boden */
    {160, 100, 56, 255},   /* Weg H */
    {160, 100, 56, 255},   /* Weg V */
    {160, 100, 56, 255},   /* Wegkreuz */
    {42, 82, 74, 255},     /* Furt */
    {78, 48, 28, 255},     /* Schlamm */
};

static void hex_digest(const uint8_t digest[32], char out[65]) {
    static const char digits[] = "0123456789abcdef";
    for (int i = 0; i < 32; ++i) {
        out[i * 2] = digits[digest[i] >> 4];
        out[i * 2 + 1] = digits[digest[i] & 0x0F];
    }
    out[64] = '\0';
}

static int write_run(const simcore_field_view_t *field, const uint8_t digest[32],
                     const uint32_t counts[SIMCORE_FIELD_COUNT]) {
    FILE *file = fopen(MAP_JSON, "w");
    if (!file) return 0;
    char hex[65];
    hex_digest(digest, hex);
    fprintf(file, "{\n  \"slice\": \"P2\",\n");
    fprintf(file, "  \"seed\": 20261128,\n");
    fprintf(file, "  \"width\": %d,\n  \"height\": %d,\n", field->width, field->height);
    fprintf(file, "  \"version\": %d,\n", field->version);
    fprintf(file, "  \"anchor\": [%d, %d],\n", field->settlement_x, field->settlement_y);
    fprintf(file, "  \"digest\": \"%s\",\n", hex);
    fprintf(file, "  \"overview\": \"20%%\",\n");
    fprintf(file, "  \"field_scale\": 3.2,\n  \"window\": [%d, %d],\n  \"target\": [%d, %d],\n",
            MAP_W, MAP_H, HOST_VIEW_W, HOST_VIEW_H);
    fprintf(file, "  \"counts\": [");
    for (int i = 0; i < SIMCORE_FIELD_COUNT; ++i) {
        fprintf(file, "%s%u", i ? "," : "", counts[i]);
    }
    fprintf(file, "]\n}\n");
    fclose(file);
    return 1;
}

int host_run_map_demo(void) {
    simcore_world_t *world = NULL;
    simcore_config_t config = {
        20261128u, 10, 144, 42000, SIMCORE_RES_BERRY, 875, 1000, 400, 700, 300
    };
    if (simcore_create(&world) != SIMCORE_OK || simcore_init(world, &config) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: Welt\n");
        simcore_destroy(world);
        return 1;
    }
    simcore_field_view_t field = { 0 };
    uint8_t digest[32] = { 0 };
    if (simcore_get_field_terrain(world, &field) != SIMCORE_OK
        || simcore_get_terrain_digest(world, digest) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: Gelände\n");
        simcore_destroy(world);
        return 1;
    }
    uint32_t counts[SIMCORE_FIELD_COUNT] = { 0 };
    Image image = GenImageColor(field.width, field.height, BLANK);
    for (int32_t y = 0; y < field.height; ++y) {
        for (int32_t x = 0; x < field.width; ++x) {
            uint8_t cell = field.cells[y * field.width + x];
            if (cell >= SIMCORE_FIELD_COUNT) cell = SIMCORE_FIELD_GRASS;
            counts[cell]++;
            ImageDrawPixel(&image, x, y, FIELD_COLOR[cell]);
        }
    }
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(MAP_W, MAP_H, "Where We Are - P2 Region");
    if (!IsWindowReady()) {
        UnloadImage(image);
        simcore_destroy(world);
        return 1;
    }
    Texture2D texture = LoadTextureFromImage(image);
    UnloadImage(image);
    if (texture.id == 0) {
        fprintf(stderr, "BLOCK: Kartentextur\n");
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    SetTextureFilter(texture, TEXTURE_FILTER_POINT);
    SetTargetFPS(60);
    RenderTexture2D target = LoadRenderTexture(HOST_VIEW_W, HOST_VIEW_H);
    SetTextureFilter(target.texture, TEXTURE_FILTER_POINT);
    for (int frame = 0; frame < 3; ++frame) {
        BeginTextureMode(target);
        ClearBackground((Color){18, 24, 28, 255});
        Rectangle source = { 0, 0, (float)field.width, (float)field.height };
        Rectangle dest = { 8.0f, 7.0f,
                           (float)field.width * FIELD_SCALE,
                           (float)field.height * FIELD_SCALE };
        DrawTexturePro(texture, source, dest, (Vector2){0, 0}, 0.0f, WHITE);
        DrawRectangleLines(7, 6, (int)dest.width + 2, (int)dest.height + 2,
                           (Color){58, 72, 86, 255});
        EndTextureMode();
        BeginDrawing();
        ClearBackground(BLACK);
        host_present(target, host_layout_for(MAP_W, MAP_H));
        EndDrawing();
    }
    bool png_ok = host_export_png(MAP_PNG);
    bool json_ok = write_run(&field, digest, counts);
    if (png_ok) printf("PNG: %s\n", MAP_PNG);
    if (json_ok) printf("JSON: %s\n", MAP_JSON);
    char hex[65];
    hex_digest(digest, hex);
    printf("Terrain: %dx%d v%d, digest %s\n", field.width, field.height,
           field.version, hex);

    UnloadRenderTexture(target);
    UnloadTexture(texture);
    CloseWindow();
    simcore_destroy(world);
    return png_ok && json_ok ? 0 : 1;
}
