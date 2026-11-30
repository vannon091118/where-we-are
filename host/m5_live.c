/* M5.0: fester Lauf auf dem Live-Weltaufbau. Der Host rechnet nichts nach;
   er tickt den Kern und schreibt den Hash fuer den Vergleich mit simcore_cli. */
#include "world_demo.h"
#include "world.h"
#include "world_view.h"
#include "session.h"
#include "m32_io.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define M5_COMMANDS "host/m5_live_commands.txt"
#define M5_EVIDENCE "docs/09-planning/bilder/m5-live-tick.json"

static bool execute_command(simcore_world_t *world, const char *command,
                            int *ticks_done, double *accumulator) {
    char name[24] = { 0 };
    int first = 0, second = 0;
    if (sscanf(command, "%23s %d %d", name, &first, &second) < 2) return false;
    if (strcmp(name, "tick") == 0) {
        if (first <= 0) return false;
        for (int i = 0; i < first; ++i) {
            if (!host_live_advance(world, ticks_done, accumulator,
                                   HOST_LIVE_TICK_SECONDS, false)) return false;
        }
        return true;
    }
    if (strcmp(name, "work") == 0) {
        if (first <= 0 || second <= 0) return false;
        simcore_command_t_payload work = {
            SIMCORE_CMD_ASSIGN_WORK, (uint32_t)first, (uint32_t)second, 0, 0
        };
        return simcore_dispatch(world, &work) == SIMCORE_OK;
    }
    return false;
}

bool host_m5_reference_hash(char out[65]) {
    simcore_world_t *world = host_build_world();
    if (!world) return false;
    char commands[8][64] = { { 0 } };
    int command_count = 0;
    int ticks_done = 0;
    double accumulator = 0.0;
    bool ok = host_m32_read_commands(M5_COMMANDS, commands, &command_count);
    for (int i = 0; ok && i < command_count; ++i) {
        ok = execute_command(world, commands[i], &ticks_done, &accumulator);
    }
    if (ok) ok = host_hash_now(world, out);
    simcore_destroy(world);
    return ok;
}

static bool write_evidence(const char *start, const char *end,
                           const char *display, const char *hud, bool same,
                           char commands[][64], int command_count,
                           int64_t tick) {
    FILE *f = fopen(M5_EVIDENCE, "wb");
    if (!f) return false;
    fprintf(f, "{\n  \"slice\": \"M5.0\",\n");
    fprintf(f, "  \"commandFile\": \"%s\",\n", M5_COMMANDS);
    fprintf(f, "  \"commands\": [");
    for (int i = 0; i < command_count; ++i) {
        if (i) fputs(", ", f);
        host_m32_json_text(f, commands[i]);
    }
    fprintf(f, "],\n  \"tick\": %lld,\n", (long long)tick);
    fprintf(f, "  \"startHash\": \"%s\",\n", start);
    fprintf(f, "  \"hash\": \"%s\",\n", end);
    fprintf(f, "  \"displayHash\": \"%s\",\n", display);
    fprintf(f, "  \"hudHash\": \"%s\",\n", hud);
    fprintf(f, "  \"sameDisplayHash\": %s\n", same ? "true" : "false");
    fprintf(f, "}\n");
    fclose(f);
    return true;
}

int host_run_world_live_check(void) {
    simcore_world_t *world = host_build_world();
    if (!world) return 1;

    int rc = 1;
    char start[65] = { 0 }, end[65] = { 0 }, display[65] = { 0 };
    char hud[65] = { 0 };
    char commands[8][64] = { { 0 } };
    int command_count = 0;
    int ticks_done = 0;
    double tick_accumulator = 0.0;
    int64_t tick = 0;
    bool same = false;
    host_world_view_t view = { 0 };

    if (!host_hash_now(world, start)) goto done;
    if (!host_m32_read_commands(M5_COMMANDS, commands, &command_count)) {
        goto done;
    }
    for (int i = 0; i < command_count; ++i) {
        if (!execute_command(world, commands[i], &ticks_done,
                             &tick_accumulator)) {
            fprintf(stderr, "BLOCK: M5-Command %s\n", commands[i]);
            goto done;
        }
    }
    if (simcore_get_tick(world, &tick) != SIMCORE_OK) goto done;
    if (!host_hash_now(world, end)) goto done;

    host_camera_set(&view.camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    host_camera_zoom(&view.camera, -0.25f, 2048.0f, 1280.0f);
    view.selected_site = 4;
    view.light_phase = 0.05f;
    if (!host_hash_now(world, display)) goto done;
    same = strcmp(end, display) == 0;
    if (!host_m5_reference_hash(hud)) goto done;

    if (!write_evidence(start, end, display, hud, same, commands, command_count,
                        tick)) {
        fprintf(stderr, "BLOCK: M5-Beleg %s\n", M5_EVIDENCE);
        goto done;
    }
    printf("M5.0 tick=%lld start=%s hash=%s hud=%s display=%s same=%s\n",
           (long long)tick, start, end, hud, display, same ? "true" : "false");
    rc = same ? 0 : 1;

done:
    simcore_destroy(world);
    return rc;
}
