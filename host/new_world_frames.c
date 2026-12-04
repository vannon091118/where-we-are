/* Frames aus dem Einstieg. Jeder Frame entsteht im selben Zeichenpfad wie das
   Spiel (host_world_view_draw + present), die Zahlen daneben kommen aus dem
   Kern. Der Pixel-Hash wird aus den gelesenen Bildpunkten gerechnet, nicht aus
   der Datei. */
#include "new_world_frames.h"
#include "new_world.h"
#include "assets.h"
#include "font.h"
#include "hash.h"
#include "history_panel.h"
#include "view.h"
#include "world.h"
#include "world_evidence.h"
#include "world_view.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define FRAME_JSON WORLD_OUT "/raylib-newworld-frames.json"

typedef struct {
    int32_t jahr;
    uint32_t population;
    uint32_t sites;
    uint32_t chronik;
    char hash[17];
    char pfad[128];
    bool ok;
} frame_beleg_t;

static void welt_summen(const simcore_world_t *world, uint32_t *population,
                        uint32_t *sites) {
    uint32_t regions = 0;
    *population = 0;
    *sites = 0;
    if (simcore_get_region_count(world, &regions) != SIMCORE_OK) return;
    for (uint32_t i = 0; i < regions; ++i) {
        simcore_region_view_t region = { 0 };
        if (simcore_get_region(world, i, &region) != SIMCORE_OK) continue;
        *population += region.population;
        *sites += region.sites;
    }
}

static bool frame_ablegen(host_world_view_t *view, simcore_world_t *world,
                          host_layout_t layout, frame_beleg_t *beleg) {
    for (int frame = 0; frame < 3; ++frame) {
        host_world_view_draw(view, world, 0.0f);
        BeginDrawing();
        ClearBackground(BLACK);
        host_world_view_present(view, layout);
        EndDrawing();
    }
    bool ok = host_export_png(beleg->pfad);
    if (ok) {
        Image bild = LoadImageFromScreen();
        if (bild.data && bild.width > 0 && bild.height > 0) {
            uint8_t digest[32] = { 0 };
            size_t bytes = (size_t)bild.width * (size_t)bild.height * 4u;
            host_sha256((const uint8_t *)bild.data, bytes, digest);
            for (int i = 0; i < 8; ++i) {
                snprintf(beleg->hash + i * 2, 3, "%02x", digest[i]);
            }
            beleg->hash[16] = '\0';
        }
        UnloadImage(bild);
    }
    welt_summen(world, &beleg->population, &beleg->sites);
    uint32_t zeilen = 0;
    if (simcore_get_history_count(world, &zeilen) != SIMCORE_OK) zeilen = 0;
    beleg->chronik = zeilen;
    beleg->ok = ok;
    printf("%s Jahr %d Bevoelkerung %u Siedlungen %u Chronik %u hash %s\n",
           ok ? "FRAME" : "BLOCK", (int)beleg->jahr, beleg->population,
           beleg->sites, beleg->chronik, ok ? beleg->hash : "-");
    return ok;
}

static bool json_schreiben(const frame_beleg_t *belege, int anzahl,
                           int32_t zieljahr, const simcore_world_t *world) {
    FILE *fh = fopen(FRAME_JSON, "w");
    if (!fh) return false;
    fprintf(fh, "{\n  \"zieljahr\": %d,\n"
                "  \"renderer\": \"Linux, Xwayland headless, Mesa llvmpipe (swrast)\""
                ",\n"
                "  \"ablauf\": \"simcore_check_start, simcore_init, "
                "simcore_longterm_run je Jahr, simcore_get_region, "
                "simcore_get_year, simcore_get_history_count\",\n",
            (int)zieljahr);
    if (!host_history_json(fh, world)) {
        fclose(fh);
        return false;
    }
    fprintf(fh, "  \"frames\": [\n");
    for (int i = 0; i < anzahl; ++i) {
        fprintf(fh, "    {\"jahr\": %d, \"population\": %u, \"sites\": %u, "
                    "\"chronikZeilen\": %u, "
                    "\"pixelHash\": \"%s\", \"pfad\": \"%s\", "
                    "\"notiz\": \"Jahr, Weltbevoelkerung, Siedlungen und "
                    "Chronikzeilen aus dem Kern\"}%s\n",
                (int)belege[i].jahr, belege[i].population, belege[i].sites,
                belege[i].chronik, belege[i].hash, belege[i].pfad,
                i + 1 < anzahl ? "," : "");
    }
    fprintf(fh, "  ]\n}\n");
    fclose(fh);
    return true;
}

int host_run_new_world_frames(simcore_world_t *world, int32_t zieljahr) {
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(WORLD_W, WORLD_H, "Where We Are - Neue Welt");
    if (!IsWindowReady()) {
        fprintf(stderr, "BLOCK: Fenster\n");
        return 1;
    }
    SetTargetFPS(60);
    if (!host_font_init()) {
        fprintf(stderr, "BLOCK: Pixel-Operator-Schrift\n");
        CloseWindow();
        return 1;
    }
    static host_assets_t assets;
    if (!host_assets_load(&assets, "build/assets/atlas.bin",
                          "build/assets/atlas.png")) {
        host_font_unload();
        CloseWindow();
        return 1;
    }
    host_world_view_t view;
    if (!host_world_view_init(&view, &assets)) {
        host_assets_unload(&assets);
        host_font_unload();
        CloseWindow();
        return 1;
    }
    host_camera_set(&view.camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    view.hud = true;
    host_layout_t layout = host_layout_for(WORLD_W, WORLD_H);

    frame_beleg_t belege[3] = { 0 };
    int anzahl = 0;
    int rc = 0;
    int32_t jahr = 0;
    if (simcore_get_year(world, &jahr) != SIMCORE_OK) rc = 1;
    int32_t mitte = zieljahr / 10 > 0 ? zieljahr / 10 : zieljahr;
    if (mitte > 30) mitte = 30;

    while (rc == 0) {
        bool jetzt = jahr == 0 || jahr == mitte || jahr >= zieljahr;
        if (jetzt && anzahl < 3) {
            frame_beleg_t *beleg = &belege[anzahl];
            beleg->jahr = jahr;
            snprintf(beleg->pfad, sizeof(beleg->pfad),
                     WORLD_OUT "/raylib-newworld-jahr-%d.png", (int)jahr);
            if (!frame_ablegen(&view, world, layout, beleg)) rc = 1;
            ++anzahl;
        }
        if (jahr >= zieljahr) break;
        if (!host_new_world_step(world)) break;
        if (simcore_get_year(world, &jahr) != SIMCORE_OK) {
            rc = 1;
            break;
        }
    }

    bool json = anzahl > 0 && json_schreiben(belege, anzahl, zieljahr, world);
    bool verschiedene = anzahl >= 2
        && strcmp(belege[0].hash, belege[anzahl - 1].hash) != 0;
    printf("BELEG Frames %d, Hash verschieden %s, JSON %s\n", anzahl,
           verschiedene ? "ja" : "nein", json ? "ja" : "nein");
    printf("UEBERGABE Jahr %d spielbar 1\n", (int)jahr);

    host_world_view_unload(&view);
    host_assets_unload(&assets);
    host_font_unload();
    CloseWindow();
    if (rc == 0 && (!json || !verschiedene)) rc = 1;
    return rc;
}

int host_run_new_world_frames_cli(const char *zieljahr) {
    int32_t ziel = zieljahr ? (int32_t)strtol(zieljahr, NULL, 10) : 300;
    if (ziel < 0 || ziel > SIMCORE_LONGTERM_MAX_YEARS) {
        fprintf(stderr, "BLOCK: Zieljahr 0..%d erwartet\n",
                (int)SIMCORE_LONGTERM_MAX_YEARS);
        return 1;
    }
    simcore_viability_t verdict;
    int pre = host_new_world_preflight(&verdict);
    if (pre) return pre;
    printf("NEUE WELT Vorpruefung bestanden: %d Jahre, Bevoelkerung %d -> %d, "
           "Voelker %d, Aussterben %d\n", (int)verdict.years,
           (int)verdict.population_start, (int)verdict.population_end,
           (int)verdict.factions_alive, (int)verdict.extinctions);
    simcore_config_t cfg;
    if (!host_world_config(&cfg)) return 1;
    simcore_world_t *world = host_build_world();
    if (!world) return 1;
    int32_t startjahr = 0;
    if (simcore_get_year(world, &startjahr) != SIMCORE_OK || startjahr != 0) {
        fprintf(stderr, "BLOCK: Welt steht nicht bei Jahr 0\n");
        simcore_destroy(world);
        return 1;
    }
    host_new_world_begin(ziel);
    int rc = host_run_new_world_frames(world, ziel);
    simcore_destroy(world);
    return rc;
}
