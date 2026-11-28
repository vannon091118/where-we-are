/* M3.3: S3 faehrt Arbeit und Bauen ueber dieselben Klickpfade wie das
   interaktive Fenster. Der Host liest Views und schickt Commands; keine
   zweite Simulationsregel. */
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

int host_run_m33_sequence(RenderTexture2D target) {
    run_t run = { 0 };
    run.command_file = "host/s3_commands.txt";
    run.run_file = HOST_OUT "/raylib-m3.3-s3-run.json";
    run.state_file = HOST_OUT "/raylib-m3.3-s3-state.json";

    char commands[MAX_COMMANDS][64] = { { 0 } };
    int command_count = 0;
    if (!host_m33_read_commands(run.command_file, commands, &command_count)) return 1;

    simcore_world_t *world = host_build_world_m32();
    if (!world) return 1;
    char start_hash[65];
    if (!host_hash_now(world, start_hash)) {
        simcore_destroy(world);
        return 1;
    }
    snprintf(run.start_hash, sizeof(run.start_hash), "%s", start_hash);
    uint32_t store = 1;
    run.start = snapshot(world, 1, store);
    host_action_state_t state;
    host_action_init(&state);
    host_layout_t layout = host_layout_for(1280, 720);
    action_rec_t actions[MAX_ACTIONS];
    memset(actions, 0, sizeof(actions));
    int action_count = 0;
    shot_t shots[MAX_SHOTS];
    memset(shots, 0, sizeof(shots));
    int shot_count = 0;
    host_click_trace_t last_trace = { 0 };
    int worker = 1;

    for (int i = 0; i < command_count; ++i) {
        const char *command = commands[i];
        if (strncmp(command, "select person ", 14) == 0) {
            int id = 0;
            if (sscanf(command + 14, "%d", &id) != 1 || id <= 0) return 1;
            worker = id;
            if (!click_selection(world, layout, HOST_SELECT_CITIZEN,
                                 (uint32_t)id, &state, &last_trace)) {
                fprintf(stderr, "BLOCK: select person %d\n", id);
                simcore_destroy(world);
                return 1;
            }
            record(actions, &action_count, command, &state, &last_trace);
            continue;
        }
        if (strcmp(command, "select build") == 0) {
            if (!click_selection(world, layout, HOST_SELECT_BUILD,
                                 HOST_BUILD_SPOT_ID, &state, &last_trace)) {
                fprintf(stderr, "BLOCK: select build\n");
                simcore_destroy(world);
                return 1;
            }
            record(actions, &action_count, command, &state, &last_trace);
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
                simcore_destroy(world);
                return 1;
            }
            if (index == HOST_TOOLBAR_WORK && !run.has_work_before) {
                run.work_before = snapshot(world, (uint32_t)worker, store);
                run.has_work_before = true;
            }
            record(actions, &action_count, command, &state, &last_trace);
            continue;
        }
        if (strncmp(command, "assign ", 7) == 0) {
            int site = 0;
            if (sscanf(command + 7, "%d", &site) != 1 || site <= 0) return 1;
            if (!click_selection(world, layout, HOST_SELECT_SITE,
                                 (uint32_t)site, &state, &last_trace)
                || !state.has_action
                || strcmp(state.action_key, "assign-work") != 0) {
                fprintf(stderr, "BLOCK: assign %d\n", site);
                simcore_destroy(world);
                return 1;
            }
            run.work_after = snapshot(world, (uint32_t)worker, store);
            run.has_work_after = true;
            record(actions, &action_count, command, &state, &last_trace);
            continue;
        }
        if (strcmp(command, "build") == 0) {
            if (!run.has_build_before) {
                run.build_before = snapshot(world, (uint32_t)worker, store);
                run.has_build_before = true;
            }
            uint32_t before = run.build_before.rooms;
            if (!click_selection(world, layout, HOST_SELECT_BUILD,
                                 HOST_BUILD_SPOT_ID, &state, &last_trace)
                || !state.has_action
                || strcmp(state.action_key, "build-room") != 0) {
                fprintf(stderr, "BLOCK: build\n");
                simcore_destroy(world);
                return 1;
            }
            run.build_after = snapshot(world, (uint32_t)worker, store);
            run.has_build_after = true;
            if (run.build_after.rooms != before + 1) {
                fprintf(stderr, "BLOCK: Raum nicht gebaut\n");
                simcore_destroy(world);
                return 1;
            }
            record(actions, &action_count, command, &state, &last_trace);
            continue;
        }
        if (strncmp(command, "shot ", 5) == 0) {
            if (shot_count >= MAX_SHOTS) return 1;
            if (!host_m33_capture_shot(&shots[shot_count], command + 5, target, world,
                                  &run, &state, &last_trace)) {
                fprintf(stderr, "BLOCK: shot %s\n", command + 5);
                simcore_destroy(world);
                return 1;
            }
            shot_count++;
            continue;
        }
        fprintf(stderr, "BLOCK: Command nicht erlaubt: %s\n", command);
        simcore_destroy(world);
        return 1;
    }
    if (!run.has_work_before || !run.has_work_after
        || !run.has_build_before || !run.has_build_after
        || shot_count != 3) {
        fprintf(stderr, "BLOCK: unvollstaendige S3\n");
        simcore_destroy(world);
        return 1;
    }
    if (run.work_after.workplace == run.work_before.workplace) {
        fprintf(stderr, "BLOCK: Arbeitsplatz unveraendert\n");
        simcore_destroy(world);
        return 1;
    }

    char current_hash[65];
    if (!host_hash_now(world, current_hash)) {
        simcore_destroy(world);
        return 1;
    }
    int64_t tick = 0, day = 0;
    simcore_get_tick(world, &tick);
    simcore_get_day(world, &day);
    const char *command_ptrs[MAX_COMMANDS];
    for (int i = 0; i < command_count; ++i) command_ptrs[i] = commands[i];
    if (!host_write_state_json_ex(run.state_file, world, current_hash, "S3",
                                  command_ptrs, (uint32_t)command_count,
                                  &state.selection)) {
        fprintf(stderr, "BLOCK: State %s\n", run.state_file);
        simcore_destroy(world);
        return 1;
    }
    if (!host_m33_write_run(&run, start_hash, current_hash, tick, day,
                       command_ptrs, command_count, actions, action_count,
                       shots, shot_count)) {
        fprintf(stderr, "BLOCK: Run %s\n", run.run_file);
        simcore_destroy(world);
        return 1;
    }
    printf("M3.3 S3 tick=%lld hash=%s work=%d->%d rooms=%u->%u branch=%lld->%lld\n",
           (long long)tick, current_hash, run.work_before.workplace,
           run.work_after.workplace, run.build_before.rooms,
           run.build_after.rooms, (long long)run.build_before.branch,
           (long long)run.build_after.branch);
    for (int i = 0; i < shot_count; ++i) {
        printf("M3.3 S3 %s pixel=%s\n", shots[i].view, shots[i].pixel_sha);
    }
    simcore_destroy(world);
    return 0;
}

bool host_m33_sequence_requested(const char *argument) {
    return argument && strcmp(argument, "S3") == 0;
}