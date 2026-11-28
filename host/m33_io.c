/* M3.3: Sequenzdatei, PNG/UI-Aufnahme und run.json. Keine Simcore-Regel. */
#include "m33_io.h"
#include "generated_content.h"
#include "m32_io.h"
#include "session.h"
#include "ui_dump.h"

#include <stdio.h>
#include <string.h>

bool host_m33_read_commands(const char *path, char commands[][64],
                            int *out_count) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "BLOCK: Sequenzdatei %s\n", path);
        return false;
    }
    char line[128];
    int count = 0;
    while (fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = 0;
        }
        if (!line[0] || line[0] == '#') continue;
        if (count >= MAX_COMMANDS) {
            fprintf(stderr, "BLOCK: zu viele Commands\n");
            fclose(f);
            return false;
        }
        snprintf(commands[count], 64, "%s", line);
        count++;
    }
    fclose(f);
    if (count <= 0) return false;
    *out_count = count;
    return true;
}

bool host_m33_capture_shot(shot_t *shot, const char *view, int width,
                           int height, RenderTexture2D target,
                           simcore_world_t *world, const run_t *run,
                           host_action_state_t *state,
                           const host_click_trace_t *trace) {
    host_layout_t layout = host_layout_for(width, height);
    shot->width = width;
    shot->height = height;
    shot->scale = layout.scale;
    shot->offset_x = layout.x;
    shot->offset_y = layout.y;
    snprintf(shot->view, sizeof(shot->view), "%s", view);
    snprintf(shot->png, sizeof(shot->png),
             HOST_OUT "/raylib-m3.3-s3-%s-%dx%d.png", view, width, height);
    snprintf(shot->ui, sizeof(shot->ui),
             HOST_OUT "/raylib-m3.3-s3-%s-%dx%d-ui.json", view, width, height);
    char current[65];
    if (!host_hash_now(world, current)) return false;
    int64_t tick = 0;
    simcore_get_tick(world, &tick);
    shot->selection = state->selection;
    snprintf(shot->tool, sizeof(shot->tool), "%s", host_tool_key(state->tool));
    snprintf(shot->notice, sizeof(shot->notice), "%s", state->notice);
    if (trace) shot->click = *trace;
    if (!host_capture_mode(target, world, (int)tick, &state->selection,
                           run->start_hash, current, state->notice, layout,
                           trace, "S3", shot->png, shot->pixel_sha, state,
                           HOST_UI_M3_3)) {
        fprintf(stderr, "BLOCK: PNG %s\n", shot->png);
        return false;
    }
    return host_ui_dump_write(shot->ui, tick, current, layout);
}

bool host_m33_write_run(const run_t *run, const char *start_hash,
                        const char *current_hash, int64_t tick, int64_t day,
                        const char *const *commands, int command_count,
                        const action_rec_t *actions, int action_count,
                        const shot_t *shots, int shot_count) {
    FILE *f = fopen(run->run_file, "wb");
    if (!f) return false;
    fputs("{\n  \"sequence\": \"S3\",\n  \"seed\": ", f);
    fprintf(f, "%llu,\n  \"tick\": %lld,\n  \"day\": %lld,\n  \"hash\": \"%s\",\n"
            "  \"startHash\": \"%s\",\n  \"sequenceFile\": \"%s\",\n"
            "  \"state\": \"%s\",\n  \"commands\": [",
            (unsigned long long)HOST_SEED, (long long)tick, (long long)day,
            current_hash, start_hash, run->command_file, run->state_file);
    for (int i = 0; i < command_count; ++i) {
        if (i) fputs(", ", f);
        host_m32_json_text(f, commands[i]);
    }
    fputs("],\n  \"evidence\": {", f);
    fprintf(f, "\"workBefore\": %d, \"workAfter\": %d, "
            "\"cyclesBefore\": %d, \"cyclesAfter\": %d, "
            "\"buildRoomsBefore\": %u, \"buildRoomsAfter\": %u, "
            "\"branchBefore\": %lld, \"branchAfter\": %lld, "
            "\"stoneBefore\": %lld, \"stoneAfter\": %lld, "
            "\"buildRoom\": %u, \"buildType\": %d, "
            "\"buildCol\": %d, \"buildRow\": %d},\n  \"actions\": [\n",
            run->work_before.workplace, run->work_after.workplace,
            run->work_before.cycles, run->work_after.cycles,
            run->build_before.rooms, run->build_after.rooms,
            (long long)run->build_before.branch,
            (long long)run->build_after.branch,
            (long long)run->build_before.stone,
            (long long)run->build_after.stone,
            run->build_after.rooms, SIMCORE_ROOM_ROAD,
            HOST_BUILD_SPOT_COL, HOST_BUILD_SPOT_ROW);
    for (int i = 0; i < action_count; ++i) {
        const action_rec_t *a = &actions[i];
        if (i) fputs(",\n", f);
        fputs("    {\"command\": ", f);
        host_m32_json_text(f, a->command);
        fputs(", \"widget\": ", f);
        host_m32_json_text(f, a->widget);
        fputs(", \"selected\": {\"kind\": ", f);
        host_m32_json_text(f, host_select_kind_key(a->selected.kind));
        fprintf(f, ", \"id\": %u}, \"tool\": ", a->selected.id);
        host_m32_json_text(f, a->tool);
        fputs(", \"notice\": ", f);
        host_m32_json_text(f, a->notice);
        fputs(", \"lastAction\": ", f);
        host_m32_json_text(f, a->action_key);
        fprintf(f, ", \"hit\": %s, \"screen\": [%.2f, %.2f], "
                "\"virtual\": [%.2f, %.2f], \"hitbox\": [%.0f, %.0f, %.0f, %.0f]}",
                a->hit ? "true" : "false", a->screen_x, a->screen_y,
                a->virtual_x, a->virtual_y, a->rect.x, a->rect.y,
                a->rect.width, a->rect.height);
    }
    fputs("\n  ],\n  \"shots\": [\n", f);
    for (int i = 0; i < shot_count; ++i) {
        const shot_t *s = &shots[i];
        if (i) fputs(",\n", f);
        fputs("    {\"file\": ", f);
        host_m32_json_text(f, s->png);
        fputs(", \"ui\": ", f);
        host_m32_json_text(f, s->ui);
        fprintf(f, ", \"width\": %d, \"height\": %d, \"scale\": %d, "
                "\"offset\": [%d, %d], \"viewport\": \"%dx%d\", "
                "\"pixelSha\": \"%s\", \"view\": ",
                s->width, s->height, s->scale, s->offset_x, s->offset_y,
                480 * s->scale, 270 * s->scale, s->pixel_sha);
        host_m32_json_text(f, s->view);
        fputs(", \"selection\": {\"kind\": ", f);
        host_m32_json_text(f, host_select_kind_key(s->selection.kind));
        fprintf(f, ", \"id\": %u}, \"tool\": ", s->selection.id);
        host_m32_json_text(f, s->tool);
        fputs(", \"notice\": ", f);
        host_m32_json_text(f, s->notice);
        fputs(", \"click\": {\"widget\": ", f);
        host_m32_json_text(f, s->click.widget);
        fprintf(f, ", \"hit\": %s, \"screen\": [%.2f, %.2f], "
                "\"virtual\": [%.2f, %.2f], \"hitbox\": [%.0f, %.0f, %.0f, %.0f]}}",
                s->click.hit ? "true" : "false", s->click.screen.x,
                s->click.screen.y, s->click.virtual_point.x,
                s->click.virtual_point.y, s->click.rect.x, s->click.rect.y,
                s->click.rect.width, s->click.rect.height);
    }
    fputs("\n  ]\n}\n", f);
    fclose(f);
    return true;
}