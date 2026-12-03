/* Phase 6: belegt den Desktop-SaveStore mit drei Slots, atomarem Ersatz,
   Korruptionserkennung und einem gerenderten Speichermenue. */
#include "assets.h"
#include "evidence_time.h"
#include "font.h"
#include "save_menu.h"
#include "save_store.h"
#include "session.h"
#include "view.h"
#include "world.h"
#include "world_view.h"

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define SAVE_CHECK_W 1920
#define SAVE_CHECK_H 1080
#define SAVE_CHECK_JSON "save-store-check.json"
#define SAVE_CHECK_PNG "save-store-menu-1920x1080.png"

static const char *yes(bool value) {
    return value ? "true" : "false";
}

static bool equal_hash(const char *left, const char *right) {
    return left && right && strcmp(left, right) == 0;
}

static void remove_slot(int slot) {
    char path[HOST_SAVE_PATH_MAX];
    char temp[HOST_SAVE_PATH_MAX + 5];
    if (!host_save_store_path(slot, path, sizeof(path))) return;
    snprintf(temp, sizeof(temp), "%s.tmp", path);
    remove(path);
    remove(temp);
}

static bool corrupt_last_byte(int slot) {
    char path[HOST_SAVE_PATH_MAX];
    if (!host_save_store_path(slot, path, sizeof(path))) return false;
    FILE *file = fopen(path, "r+b");
    if (!file) return false;
    bool ok = fseek(file, -1, SEEK_END) == 0;
    int byte = ok ? fgetc(file) : EOF;
    ok = ok && byte != EOF && fseek(file, -1, SEEK_END) == 0
        && fputc(byte ^ 0xFF, file) != EOF;
    if (fclose(file) != 0) ok = false;
    return ok;
}

static bool temp_absent(int slot) {
    char path[HOST_SAVE_PATH_MAX];
    char temp[HOST_SAVE_PATH_MAX + 5];
    struct stat info;
    if (!host_save_store_path(slot, path, sizeof(path))) return false;
    snprintf(temp, sizeof(temp), "%s.tmp", path);
    return stat(temp, &info) != 0;
}

static bool write_temp_garbage(int slot) {
    char path[HOST_SAVE_PATH_MAX];
    char temp[HOST_SAVE_PATH_MAX + 5];
    if (!host_save_store_path(slot, path, sizeof(path))) return false;
    snprintf(temp, sizeof(temp), "%s.tmp", path);
    FILE *file = fopen(temp, "wb");
    if (!file) return false;
    bool ok = fwrite("kaputt", 1, 6, file) == 6;
    if (fclose(file) != 0) ok = false;
    return ok;
}

static void remove_temp(int slot) {
    char path[HOST_SAVE_PATH_MAX];
    char temp[HOST_SAVE_PATH_MAX + 5];
    if (!host_save_store_path(slot, path, sizeof(path))) return;
    snprintf(temp, sizeof(temp), "%s.tmp", path);
    remove(temp);
}

static bool export_exact(const char *path) {
    Image screen = LoadImageFromScreen();
    if (!screen.data) return false;
    if (screen.width < SAVE_CHECK_W || screen.height < SAVE_CHECK_H) {
        ImageResize(&screen, SAVE_CHECK_W, SAVE_CHECK_H);
    } else if (screen.width != SAVE_CHECK_W || screen.height != SAVE_CHECK_H) {
        float offset_y = (float)(screen.height - SAVE_CHECK_H);
        ImageCrop(&screen, (Rectangle){ 0, offset_y, (float)SAVE_CHECK_W,
                                        (float)SAVE_CHECK_H });
    }
    bool ok = ExportImage(screen, path);
    UnloadImage(screen);
    return ok;
}

static bool capture_menu(host_world_view_t *view, simcore_world_t *world,
                         const host_save_menu_t *menu, const char *path) {
    SetWindowSize(SAVE_CHECK_W, SAVE_CHECK_H);
    host_layout_t layout = host_layout_for(SAVE_CHECK_W, SAVE_CHECK_H);
    host_camera_set(&view->camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    view->hud = true;
    for (int frame = 0; frame < 3; ++frame) {
        /* Belegbild: fester Takt statt Wanduhr, damit der Lauf reproduzierbar bleibt. */
        host_world_view_draw(view, world, HOST_EVIDENCE_SECONDS);
        BeginTextureMode(view->target);
        host_save_menu_draw(menu);
        EndTextureMode();
        BeginDrawing();
        ClearBackground((Color){ 8, 10, 13, 255 });
        host_world_view_present(view, layout);
        EndDrawing();
    }
    return export_exact(path);
}

static bool write_evidence(const char *json_path, const char *menu_path,
                           const char *hash, int slot,
                           bool saved, bool roundtrip, bool citizen_stable,
                           bool second_save, bool corrupt_rejected,
                           bool corrupt_hash_stable, bool abort_rejected,
                           bool previous_kept, bool temp_removed,
                           bool missing_rejected, bool missing_hash_stable,
                           bool stale_temp_ignored, bool menu_save,
                           bool menu_load, bool menu_tick) {
    FILE *file = fopen(json_path, "wb");
    if (!file) return false;
    fprintf(file, "{\n  \"slice\": \"Phase6\",\n");
    fprintf(file, "  \"adapter\": \"Desktop\",\n");
    fprintf(file, "  \"slotCount\": %d,\n", HOST_SAVE_SLOTS);
    fprintf(file, "  \"slot\": %d,\n", slot);
    fprintf(file, "  \"hash\": \"%s\",\n", hash);
    fprintf(file, "  \"saved\": %s,\n", yes(saved));
    fprintf(file, "  \"roundtripHash\": %s,\n", yes(roundtrip));
    fprintf(file, "  \"citizenCountStable\": %s,\n", yes(citizen_stable));
    fprintf(file, "  \"secondSaveStable\": %s,\n", yes(second_save));
    fprintf(file, "  \"corruptRejected\": %s,\n", yes(corrupt_rejected));
    fprintf(file, "  \"corruptHashStable\": %s,\n", yes(corrupt_hash_stable));
    fprintf(file, "  \"abortRejected\": %s,\n", yes(abort_rejected));
    fprintf(file, "  \"previousKept\": %s,\n", yes(previous_kept));
    fprintf(file, "  \"tempRemoved\": %s,\n", yes(temp_removed));
    fprintf(file, "  \"missingRejected\": %s,\n", yes(missing_rejected));
    fprintf(file, "  \"missingHashStable\": %s,\n", yes(missing_hash_stable));
    fprintf(file, "  \"staleTempIgnored\": %s,\n", yes(stale_temp_ignored));
    fprintf(file, "  \"menuSave\": %s,\n", yes(menu_save));
    fprintf(file, "  \"menuLoad\": %s,\n", yes(menu_load));
    fprintf(file, "  \"menuTickSynced\": %s,\n", yes(menu_tick));
    fprintf(file, "  \"menuImage\": \"%s\"\n}\n", menu_path);
    fclose(file);
    return true;
}

int host_run_save_check(void) {
    const char *out = getenv("SAVE_OUT_DIR");
    const char *dir = getenv("HOST_SAVE_DIR");
    if (!out || !*out) out = "docs/09-planning/bilder";
    if (!dir || !*dir) dir = "build/save-check";
    host_save_store_set_dir(dir);
    /* Slot 1 und 2 werden ueberschrieben; nur Slot 3 muss fuer den
       Fehlt-Fall wirklich leer sein. */
    remove_slot(3);

    simcore_world_t *world = host_build_world();
    if (!world) return 1;
    int ticks = 0;
    char hash0[65] = { 0 };
    uint32_t citizens0 = 0;
    char notice[96] = { 0 };
    bool ok = host_advance_ticks(world, &ticks, 25)
        && host_hash_now(world, hash0)
        && simcore_get_citizen_count(world, &citizens0) == SIMCORE_OK;
    bool saved = ok && host_save_store_save(world, 1, notice, sizeof(notice));

    simcore_world_t *loaded = host_build_world();
    char hash1[65] = { 0 };
    uint32_t citizens1 = 0;
    bool roundtrip = saved && loaded
        && host_save_store_load(loaded, 1, notice, sizeof(notice))
        && host_hash_now(loaded, hash1) && equal_hash(hash0, hash1)
        && simcore_get_citizen_count(loaded, &citizens1) == SIMCORE_OK
        && citizens1 == citizens0;

    simcore_world_t *second = host_build_world();
    char hash2[65] = { 0 };
    uint32_t citizens2 = 0;
    bool second_save = roundtrip
        && host_save_store_save(loaded, 2, notice, sizeof(notice))
        && second
        && host_save_store_load(second, 2, notice, sizeof(notice))
        && host_hash_now(second, hash2) && equal_hash(hash0, hash2)
        && simcore_get_citizen_count(second, &citizens2) == SIMCORE_OK
        && citizens2 == citizens0;

    bool corrupt_hash_stable = false;
    bool corrupt_rejected = false;
    if (corrupt_last_byte(1)) {
        simcore_world_t *corrupt = host_build_world();
        char before[65] = { 0 };
        char after[65] = { 0 };
        if (corrupt && host_hash_now(corrupt, before)) {
            corrupt_rejected =
                !host_save_store_load(corrupt, 1, notice, sizeof(notice))
                && host_save_store_last_result() == SIMCORE_ERR_SAVE_CORRUPT;
            corrupt_hash_stable = host_hash_now(corrupt, after)
                && equal_hash(before, after);
        }
        if (corrupt) simcore_destroy(corrupt);
    }
    bool restored = host_save_store_save(world, 1, notice, sizeof(notice));

    char abort_notice[96] = { 0 };
    bool abort_rejected = !host_save_store_save_with_abort(
        world, 1, true, abort_notice, sizeof(abort_notice));
    simcore_world_t *previous = host_build_world();
    char previous_hash[65] = { 0 };
    bool previous_kept = restored && previous
        && host_save_store_load(previous, 1, notice, sizeof(notice))
        && host_hash_now(previous, previous_hash)
        && equal_hash(hash0, previous_hash);
    bool temp_removed = temp_absent(1);

    bool stale_temp_ignored = false;
    if (write_temp_garbage(1)) {
        simcore_world_t *stale = host_build_world();
        char stale_hash[65] = { 0 };
        stale_temp_ignored = stale
            && host_save_store_load(stale, 1, notice, sizeof(notice))
            && host_hash_now(stale, stale_hash) && equal_hash(hash0, stale_hash);
        if (stale) simcore_destroy(stale);
        remove_temp(1);
        temp_removed = temp_removed && temp_absent(1);
    }

    simcore_world_t *missing = host_build_world();
    char missing_before[65] = { 0 };
    char missing_after[65] = { 0 };
    bool missing_rejected = false;
    bool missing_hash_stable = false;
    if (missing && host_hash_now(missing, missing_before)) {
        missing_rejected = !host_save_store_load(missing, 3, notice,
                                                 sizeof(notice));
        missing_hash_stable = host_hash_now(missing, missing_after)
            && equal_hash(missing_before, missing_after);
    }

    host_save_menu_t menu;
    host_save_menu_init(&menu);
    menu.slot = 1;
    int menu_ticks = ticks;
    bool menu_save = host_save_menu_action(&menu, world, &menu_ticks,
                                           HOST_SAVE_MENU_SAVE);
    simcore_world_t *menu_world = host_build_world();
    int menu_ticks_loaded = 0;
    bool menu_load = menu_world
        && host_save_menu_action(&menu, menu_world, &menu_ticks_loaded,
                                 HOST_SAVE_MENU_LOAD);
    char menu_hash[65] = { 0 };
    int64_t menu_tick = -1;
    bool menu_tick_ok = menu_load && host_hash_now(menu_world, menu_hash)
        && equal_hash(hash0, menu_hash)
        && simcore_get_tick(menu_world, &menu_tick) == SIMCORE_OK
        && menu_ticks_loaded == (int)menu_tick;

    char menu_path[HOST_SAVE_PATH_MAX];
    char json_path[HOST_SAVE_PATH_MAX];
    snprintf(menu_path, sizeof(menu_path), "%s/%s", out, SAVE_CHECK_PNG);
    snprintf(json_path, sizeof(json_path), "%s/%s", out, SAVE_CHECK_JSON);
    bool menu_image = false;
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(SAVE_CHECK_W, SAVE_CHECK_H, "Where We Are - SaveStore");
    if (IsWindowReady() && host_font_init()) {
        static host_assets_t assets;
        host_world_view_t view;
        bool assets_loaded = host_assets_load(&assets, "build/assets/atlas.bin",
                                               "build/assets/atlas.png");
        if (assets_loaded && host_world_view_init(&view, &assets)) {
            menu.open = true;
            menu.slot = 2;
            snprintf(menu.notice, sizeof(menu.notice), "Slot 1 geladen");
            menu.notice_ok = true;
            menu_image = capture_menu(&view, world, &menu, menu_path);
            host_world_view_unload(&view);
        }
        if (assets_loaded) host_assets_unload(&assets);
        host_font_unload();
    }
    CloseWindow();

    bool all = ok && saved && roundtrip && second_save && corrupt_rejected
        && corrupt_hash_stable && abort_rejected && previous_kept
        && temp_removed && missing_rejected && missing_hash_stable
        && stale_temp_ignored && menu_save && menu_load && menu_tick_ok
        && menu_image;
    bool evidence = write_evidence(
        json_path, menu_path, hash0, 1, saved, roundtrip, citizens1 == citizens0,
        second_save, corrupt_rejected, corrupt_hash_stable, abort_rejected,
        previous_kept, temp_removed, missing_rejected, missing_hash_stable,
        stale_temp_ignored, menu_save, menu_load, menu_tick_ok);
    if (loaded) simcore_destroy(loaded);
    if (second) simcore_destroy(second);
    if (previous) simcore_destroy(previous);
    if (missing) simcore_destroy(missing);
    if (menu_world) simcore_destroy(menu_world);
    simcore_destroy(world);
    if (!all || !evidence) {
        fprintf(stderr, "BLOCK: SaveStore-Beleg (%s)\n", notice);
        return 1;
    }
    printf("SAVE PASS Slot 1/2, Roundtrip %s, Korruption verworfen, "
           "Abbruch erhaelt alten Stand, Menue %s\n", hash0, menu_image
               ? "1920x1080" : "BLOCK");
    return 0;
}
