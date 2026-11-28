/* M3.3: S3 faehrt Arbeit und Bauen ueber dieselben Klickpfade wie das
   interaktive Fenster. Der Host liest Views und schickt Commands; keine
   zweite Simulationsregel. Je Aufloesung wird dieselbe Sequenz auf einer
   frischen M3.2-Welt gespielt; nur Layout und Belegpfade unterscheiden sich. */
#include "m33.h"
#include "m33_io.h"
#include "actions.h"
#include "generated_content.h"
#include "session.h"
#include "state_dump.h"
#include "ui_chrome.h"
#include "world.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define HOST_OUT "docs/09-planning/bilder"
#define MAX_COMMANDS 16
#define MAX_SHOTS 4
#define MAX_ACTIONS 16
#define MAX_RESOLUTIONS 3
#define MAX_TOTAL_SHOTS (MAX_SHOTS * MAX_RESOLUTIONS)

typedef struct {
    run_t run;
    char start_hash[65];
    char current_hash[65];
    int64_t tick;
    int64_t day;
    shot_t shots[MAX_SHOTS];
    int shot_count;
    action_rec_t actions[MAX_ACTIONS];
    int action_count;
} pass_t;

static const int resolutions[MAX_RESOLUTIONS][2] = {
    { 960, 540 }, { 1280, 720 }, { 1920, 1080 }
};
static int64_t site_amount(const simcore_world_t *world, uint32_t site,
                           int32_t resource) {
    int64_t value = 0;
    if (resource >= 0) {
        simcore_get_site_resource(world, site, (simcore_resource_t)resource,
                                  &value);
    }
    return value;
}

static bool citizen_state(const simcore_world_t *world, uint32_t id,
                          int32_t *workplace, int32_t *cycles,
                          int32_t *progress) {
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) return false;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_citizen_view_t view = { 0 };
        if (simcore_get_citizen(world, i, &view) != SIMCORE_OK) continue;
        if (view.id != id) continue;
        if (workplace) *workplace = (int32_t)view.workplace;
        if (cycles) *cycles = view.work_cycles;
        if (progress) *progress = view.work_progress;
        return true;
    }
    return false;
}

static snap_t snapshot(const simcore_world_t *world, uint32_t citizen,
                       uint32_t store_site) {
    snap_t snap = { 0 };
    citizen_state(world, citizen, &snap.workplace, &snap.cycles,
                  &snap.progress);
    simcore_get_room_count(world, &snap.rooms);
    snap.branch = site_amount(world, store_site, 0);
    snap.stone = site_amount(world, store_site, 2);
    return snap;
}

static bool click_rect(simcore_world_t *world, host_layout_t layout,
                       Rectangle rect, host_action_state_t *state,
                       host_click_trace_t *trace) {
    Vector2 screen = {
        (float)layout.x + (rect.x + rect.width * 0.5f) * (float)layout.scale,
        (float)layout.y + (rect.y + rect.height * 0.5f) * (float)layout.scale
    };
    return host_action_click(world, layout, screen, state, trace);
}

static bool click_selection(simcore_world_t *world, host_layout_t layout,
                            host_select_kind_t kind, uint32_t id,
                            host_action_state_t *state,
                            host_click_trace_t *trace) {
    host_selection_t wanted = { kind, id };
    Rectangle rect = { 0 };
    if (!host_selection_rect(world, &wanted, &rect)) return false;
    return click_rect(world, layout, rect, state, trace);
}

static void record(action_rec_t *records, int *count, const char *command,
                   const host_action_state_t *state,
                   const host_click_trace_t *trace) {
    if (*count >= MAX_ACTIONS) return;
    action_rec_t *record = &records[(*count)++];
    memset(record, 0, sizeof(*record));
    snprintf(record->command, sizeof(record->command), "%s", command);
    if (trace) {
        snprintf(record->widget, sizeof(record->widget), "%s", trace->widget);
        record->selected = trace->selected;
        record->hit = trace->hit;
        record->screen_x = trace->screen.x;
        record->screen_y = trace->screen.y;
        record->virtual_x = trace->virtual_point.x;
        record->virtual_y = trace->virtual_point.y;
        record->rect = trace->rect;
    }
    snprintf(record->tool, sizeof(record->tool), "%s",
             host_tool_key(state->tool));
    snprintf(record->notice, sizeof(record->notice), "%s", state->notice);
    snprintf(record->action_key, sizeof(record->action_key), "%s",
             state->has_action ? state->action_key : "");
}

static bool play_pass(int width, int height, RenderTexture2D target,
                      const char commands[MAX_COMMANDS][64], int command_count,
                      pass_t *pass) {
    memset(pass, 0, sizeof(*pass));
    run_t *run = &pass->run;
    run->command_file = "host/s3_commands.txt";
    run->run_file = HOST_OUT "/raylib-m3.3-s3-run.json";
    run->state_file = HOST_OUT "/raylib-m3.3-s3-state.json";

    simcore_world_t *world = host_build_world_m32();
    if (!world) return false;
    char start_hash[65];
    if (!host_hash_now(world, start_hash)) goto fail;
    snprintf(pass->start_hash, sizeof(pass->start_hash), "%s", start_hash);
    snprintf(run->start_hash, sizeof(run->start_hash), "%s", start_hash);
    uint32_t store = 1;
    run->start = snapshot(world, 1, store);
    host_action_state_t state;
    host_action_init(&state);
    host_layout_t layout = host_layout_for(width, height);
    host_click_trace_t last_trace = { 0 };
    int worker = 1;

    for (int i = 0; i < command_count; ++i) {
        const char *command = commands[i];
        if (strncmp(command, "select person ", 14) == 0) {
            int id = 0;
            if (sscanf(command + 14, "%d", &id) != 1 || id <= 0) goto fail;
            worker = id;
            if (!click_selection(world, layout, HOST_SELECT_CITIZEN,
                                 (uint32_t)id, &state, &last_trace)) {
                fprintf(stderr, "BLOCK: select person %d\n", id);
                goto fail;
            }
            record(pass->actions, &pass->action_count, command, &state,
                   &last_trace);
            continue;
        }
        if (strcmp(command, "select build") == 0) {
            if (!click_selection(world, layout, HOST_SELECT_BUILD,
                                 HOST_BUILD_SPOT_ID, &state, &last_trace)) {
                fprintf(stderr, "BLOCK: select build\n");
                goto fail;
            }
            record(pass->actions, &pass->action_count, command, &state,
                   &last_trace);
            continue;
        }
        if (strncmp(command, "tool ", 5) == 0) {
            int index = -1;
            if (strcmp(command + 5, "work") == 0) index = HOST_TOOLBAR_WORK;
            else if (strcmp(command + 5, "build") == 0) index = HOST_TOOLBAR_BUILD;
            if (index < 0
                || !click_rect(world, layout, host_toolbar_rect(index),
                               &state, &last_trace)) {
                fprintf(stderr, "BLOCK: tool %s\n", command + 5);
                goto fail;
            }
            if (index == HOST_TOOLBAR_WORK && !run->has_work_before) {
                run->work_before = snapshot(world, (uint32_t)worker, store);
                run->has_work_before = true;
            }
            record(pass->actions, &pass->action_count, command, &state,
                   &last_trace);
            continue;
        }
        if (strncmp(command, "assign ", 7) == 0) {
            int site = 0;
            if (sscanf(command + 7, "%d", &site) != 1 || site <= 0) goto fail;
            if (!click_selection(world, layout, HOST_SELECT_SITE,
                                 (uint32_t)site, &state, &last_trace)
                || !state.has_action
                || strcmp(state.action_key, "assign-work") != 0) {
                fprintf(stderr, "BLOCK: assign %d\n", site);
                goto fail;
            }
            run->work_after = snapshot(world, (uint32_t)worker, store);
            run->has_work_after = true;
            record(pass->actions, &pass->action_count, command, &state,
                   &last_trace);
            continue;
        }
        if (strcmp(command, "build") == 0) {
            if (!run->has_build_before) {
                run->build_before = snapshot(world, (uint32_t)worker, store);
                run->has_build_before = true;
            }
            uint32_t before = run->build_before.rooms;
            if (!click_selection(world, layout, HOST_SELECT_BUILD,
                                 HOST_BUILD_SPOT_ID, &state, &last_trace)
                || !state.has_action
                || strcmp(state.action_key, "build-room") != 0) {
                fprintf(stderr, "BLOCK: build\n");
                goto fail;
            }
            run->build_after = snapshot(world, (uint32_t)worker, store);
            run->has_build_after = true;
            if (run->build_after.rooms != before + 1) {
                fprintf(stderr, "BLOCK: Raum nicht gebaut\n");
                goto fail;
            }
            record(pass->actions, &pass->action_count, command, &state,
                   &last_trace);
            continue;
        }
        if (strncmp(command, "shot ", 5) == 0) {
            if (pass->shot_count >= MAX_SHOTS) goto fail;
            if (!host_m33_capture_shot(&pass->shots[pass->shot_count],
                                       command + 5, width, height, target,
                                       world, run, &state, &last_trace)) {
                fprintf(stderr, "BLOCK: shot %s\n", command + 5);
                goto fail;
            }
            pass->shot_count++;
            continue;
        }
        fprintf(stderr, "BLOCK: Command nicht erlaubt: %s\n", command);
        goto fail;
    }
    if (!run->has_work_before || !run->has_work_after
        || !run->has_build_before || !run->has_build_after
        || pass->shot_count != 3) {
        fprintf(stderr, "BLOCK: unvollstaendige S3\n");
        goto fail;
    }
    if (run->work_after.workplace == run->work_before.workplace) {
        fprintf(stderr, "BLOCK: Arbeitsplatz unveraendert\n");
        goto fail;
    }

    if (!host_hash_now(world, pass->current_hash)) goto fail;
    simcore_get_tick(world, &pass->tick);
    simcore_get_day(world, &pass->day);
    if (width == 1280 && height == 720) {
        const char *command_ptrs[MAX_COMMANDS];
        for (int i = 0; i < command_count; ++i) command_ptrs[i] = commands[i];
        if (!host_write_state_json_ex(run->state_file, world,
                                      pass->current_hash, "S3", command_ptrs,
                                      (uint32_t)command_count,
                                      &state.selection)) {
            fprintf(stderr, "BLOCK: State %s\n", run->state_file);
            goto fail;
        }
    }
    simcore_destroy(world);
    return true;

fail:
    simcore_destroy(world);
    return false;
}

int host_run_m33_sequence(RenderTexture2D target) {
    char commands[MAX_COMMANDS][64] = { { 0 } };
    int command_count = 0;
    if (!host_m33_read_commands("host/s3_commands.txt", commands,
                                &command_count)) {
        return 1;
    }

    pass_t passes[MAX_RESOLUTIONS];
    memset(passes, 0, sizeof(passes));
    for (int res = 0; res < MAX_RESOLUTIONS; ++res) {
        if (!play_pass(resolutions[res][0], resolutions[res][1], target,
                       commands, command_count, &passes[res])) {
            return 1;
        }
    }
    for (int res = 1; res < MAX_RESOLUTIONS; ++res) {
        if (strcmp(passes[0].start_hash, passes[res].start_hash) != 0
            || strcmp(passes[1].current_hash, passes[res].current_hash) != 0
            || passes[1].tick != passes[res].tick
            || passes[1].day != passes[res].day) {
            fprintf(stderr, "BLOCK: S3-Zustand weicht nach Aufloesung ab\n");
            return 1;
        }
    }

    shot_t shots[MAX_TOTAL_SHOTS];
    memset(shots, 0, sizeof(shots));
    int shot_count = 0;
    for (int view = 0; view < MAX_RESOLUTIONS; ++view) {
        for (int res = 0; res < MAX_RESOLUTIONS; ++res) {
            shots[shot_count++] = passes[res].shots[view];
        }
    }

    run_t *run = &passes[1].run;
    const char *command_ptrs[MAX_COMMANDS];
    for (int i = 0; i < command_count; ++i) command_ptrs[i] = commands[i];
    if (!host_m33_write_run(run, passes[1].start_hash,
                            passes[1].current_hash, passes[1].tick,
                            passes[1].day, command_ptrs, command_count,
                            passes[1].actions, passes[1].action_count,
                            shots, shot_count)) {
        fprintf(stderr, "BLOCK: Run %s\n", run->run_file);
        return 1;
    }
    printf("M3.3 S3 tick=%lld hash=%s work=%d->%d rooms=%u->%u branch=%lld->%lld\n",
           (long long)passes[1].tick, passes[1].current_hash,
           run->work_before.workplace, run->work_after.workplace,
           run->build_before.rooms, run->build_after.rooms,
           (long long)run->build_before.branch,
           (long long)run->build_after.branch);
    for (int i = 0; i < shot_count; ++i) {
        printf("M3.3 S3 %s %dx%d pixel=%s\n", shots[i].view,
               shots[i].width, shots[i].height, shots[i].pixel_sha);
    }
    return 0;
}

bool host_m33_sequence_requested(const char *argument) {
    return argument && strcmp(argument, "S3") == 0;
}
