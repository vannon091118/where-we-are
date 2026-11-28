/* M3.4: sichtbare Sequenz S4. Eine frische M3.4-Welt je Aufloesung;
   dieselben echten Commands, nur Layout und Belegpfade unterscheiden sich. */
#include "m34.h"
#include "m34_io.h"
#include "generated_content.h"
#include "m32_io.h"
#include "session.h"
#include "state_dump.h"
#include "ui_m34.h"
#include "world.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define HOST_OUT "docs/09-planning/bilder"
#define M34_SHOTS 3
#define M34_RESOLUTIONS 3
#define M34_ACTIONS 32

typedef struct {
    char start_hash[65];
    char current_hash[65];
    int64_t tick;
    int64_t day;
    shot_t shots[M34_SHOTS];
    int shot_count;
    action_rec_t actions[M34_ACTIONS];
    int action_count;
    int64_t food_start;
} pass_t;

static const int resolutions[M34_RESOLUTIONS][2] = {
    { 960, 540 }, { 1280, 720 }, { 1920, 1080 }
};

static bool click_person(simcore_world_t *world, host_layout_t layout,
                         uint32_t id, host_selection_t *selection,
                         host_click_trace_t *trace) {
    if (!selection || !trace || id == 0 || id > 5) return false;
    if (!host_select_citizen(world, id)) return false;
    Rectangle rect = host_m34_person_rect(id - 1);
    Vector2 virtual = { rect.x + rect.width * 0.5f,
                        rect.y + rect.height * 0.5f };
    memset(trace, 0, sizeof(*trace));
    trace->hit = true;
    trace->screen.x = (float)layout.x + virtual.x * (float)layout.scale;
    trace->screen.y = (float)layout.y + virtual.y * (float)layout.scale;
    trace->virtual_point = virtual;
    trace->rect = rect;
    trace->selected = (host_selection_t){ HOST_SELECT_CITIZEN, id };
    snprintf(trace->widget, sizeof(trace->widget), "m34.person.%u", id);
    *selection = trace->selected;
    return true;
}

static void record(action_rec_t *records, int *count, const char *command,
                   const host_selection_t *selection,
                   const host_click_trace_t *trace, const char *action_key) {
    if (*count >= M34_ACTIONS) return;
    action_rec_t *record = &records[(*count)++];
    memset(record, 0, sizeof(*record));
    snprintf(record->command, sizeof(record->command), "%s", command);
    if (selection) record->selected = *selection;
    snprintf(record->tool, sizeof(record->tool), "m34");
    snprintf(record->action_key, sizeof(record->action_key), "%s",
             action_key ? action_key : "");
    if (trace) {
        snprintf(record->widget, sizeof(record->widget), "%s", trace->widget);
        record->hit = trace->hit;
        record->screen_x = trace->screen.x;
        record->screen_y = trace->screen.y;
        record->virtual_x = trace->virtual_point.x;
        record->virtual_y = trace->virtual_point.y;
        record->rect = trace->rect;
        snprintf(record->notice, sizeof(record->notice), "P%u gewaehlt",
                 trace->selected.id);
    }
}

static bool dispatch(simcore_world_t *world, int cmd, uint32_t a, uint32_t b) {
    simcore_command_t_payload command = { cmd, a, b, 0, 0 };
    return simcore_dispatch(world, &command) == SIMCORE_OK;
}

static bool play_pass(int width, int height, RenderTexture2D target,
                      char commands[][64], int command_count, pass_t *pass) {
    memset(pass, 0, sizeof(*pass));
    simcore_world_t *world = host_build_world_m34();
    if (!world) return false;
    char start_hash[65];
    if (!host_hash_now(world, start_hash)) goto fail;
    snprintf(pass->start_hash, sizeof(pass->start_hash), "%s", start_hash);
    pass->food_start = host_total_amount(world, HOST_FOOD_RESOURCE);
    host_layout_t layout = host_layout_for(width, height);
    host_selection_t selection = { HOST_SELECT_NONE, 0 };
    host_click_trace_t trace = { 0 };
    int ticks_done = 0;
    for (int i = 0; i < command_count; ++i) {
        const char *command = commands[i];
        if (strncmp(command, "select person ", 14) == 0) {
            int id = 0;
            if (sscanf(command + 14, "%d", &id) != 1
                || !click_person(world, layout, (uint32_t)id, &selection,
                                 &trace)) {
                fprintf(stderr, "BLOCK: M3.4 select %s\n", command);
                goto fail;
            }
            record(pass->actions, &pass->action_count, command, &selection,
                   &trace, "");
            continue;
        }
        if (strncmp(command, "tick ", 5) == 0) {
            int count = 0;
            if (sscanf(command + 5, "%d", &count) != 1 || count <= 0
                || !host_advance_ticks(world, &ticks_done, count)) {
                fprintf(stderr, "BLOCK: M3.4 tick %s\n", command);
                goto fail;
            }
            continue;
        }
        if (strncmp(command, "recipe ", 7) == 0) {
            unsigned person = 0, recipe = 0;
            if (sscanf(command + 7, "%u %u", &person, &recipe) != 2
                || !dispatch(world, SIMCORE_CMD_ASSIGN_RECIPE, person, recipe)) {
                fprintf(stderr, "BLOCK: M3.4 recipe %s\n", command);
                goto fail;
            }
            record(pass->actions, &pass->action_count, command, &selection,
                   NULL, "assign-recipe");
            continue;
        }
        if (strncmp(command, "work ", 5) == 0) {
            unsigned person = 0, site = 0;
            if (sscanf(command + 5, "%u %u", &person, &site) != 2
                || !dispatch(world, SIMCORE_CMD_ASSIGN_WORK, person, site)) {
                fprintf(stderr, "BLOCK: M3.4 work %s\n", command);
                goto fail;
            }
            record(pass->actions, &pass->action_count, command, &selection,
                   NULL, "assign-work");
            continue;
        }
        if (strncmp(command, "shot ", 5) == 0) {
            if (pass->shot_count >= M34_SHOTS
                || !host_m34_capture_shot(&pass->shots[pass->shot_count],
                                           command + 5, width, height, target,
                                           world, start_hash, &selection,
                                           &trace)) {
                fprintf(stderr, "BLOCK: M3.4 shot %s\n", command + 5);
                goto fail;
            }
            pass->shot_count++;
            continue;
        }
        fprintf(stderr, "BLOCK: M3.4-Command nicht erlaubt: %s\n", command);
        goto fail;
    }
    if (pass->shot_count != M34_SHOTS) {
        fprintf(stderr, "BLOCK: M3.4 braucht drei Ansichten\n");
        goto fail;
    }
    if (!host_hash_now(world, pass->current_hash)) goto fail;
    simcore_get_tick(world, &pass->tick);
    simcore_get_day(world, &pass->day);
    if (width == 1280 && height == 720) {
        const char *pointers[M34_MAX_COMMANDS];
        for (int i = 0; i < command_count; ++i) pointers[i] = commands[i];
        if (!host_write_state_json_ex(HOST_OUT "/raylib-m3.4-s4-state.json",
                                      world, pass->current_hash, "S4", pointers,
                                      (uint32_t)command_count, &selection))
            goto fail;
    }
    simcore_destroy(world);
    return true;

fail:
    simcore_destroy(world);
    return false;
}

static void write_actions(FILE *f, const pass_t *pass) {
    for (int i = 0; i < pass->action_count; ++i) {
        const action_rec_t *a = &pass->actions[i];
        if (i) fputs(",\n", f);
        fputs("    {\"command\": ", f); host_m32_json_text(f, a->command);
        fputs(", \"widget\": ", f); host_m32_json_text(f, a->widget);
        fputs(", \"selected\": {\"kind\": ", f);
        host_m32_json_text(f, host_select_kind_key(a->selected.kind));
        fprintf(f, ", \"id\": %u}, \"tool\": ", a->selected.id);
        host_m32_json_text(f, a->tool);
        fputs(", \"notice\": ", f); host_m32_json_text(f, a->notice);
        fputs(", \"lastAction\": ", f); host_m32_json_text(f, a->action_key);
        fprintf(f, ", \"hit\": %s, \"screen\": [%.2f, %.2f], "
                "\"virtual\": [%.2f, %.2f], \"hitbox\": [%.0f, %.0f, %.0f, %.0f]}",
                a->hit ? "true" : "false", a->screen_x, a->screen_y,
                a->virtual_x, a->virtual_y, a->rect.x, a->rect.y,
                a->rect.width, a->rect.height);
    }
}

static void write_shots(FILE *f, const shot_t *shots, int shot_count) {
    for (int i = 0; i < shot_count; ++i) {
        const shot_t *s = &shots[i];
        if (i) fputs(",\n", f);
        fputs("    {\"file\": ", f); host_m32_json_text(f, s->png);
        fputs(", \"ui\": ", f); host_m32_json_text(f, s->ui);
        fprintf(f, ", \"width\": %d, \"height\": %d, \"scale\": %d, "
                "\"offset\": [%d, %d], \"viewport\": \"%dx%d\", "
                "\"pixelSha\": \"%s\", \"view\": ", s->width, s->height,
                s->scale, s->offset_x, s->offset_y, 480 * s->scale,
                270 * s->scale, s->pixel_sha);
        host_m32_json_text(f, s->view);
        fputs(", \"selection\": {\"kind\": ", f);
        host_m32_json_text(f, host_select_kind_key(s->selection.kind));
        fprintf(f, ", \"id\": %u}, \"tool\": ", s->selection.id);
        host_m32_json_text(f, s->tool);
        fputs(", \"notice\": ", f); host_m32_json_text(f, s->notice);
        fputs(", \"click\": {\"widget\": ", f);
        host_m32_json_text(f, s->click.widget);
        fprintf(f, ", \"hit\": %s, \"screen\": [%.2f, %.2f], "
                "\"virtual\": [%.2f, %.2f], \"hitbox\": [%.0f, %.0f, %.0f, %.0f]}}",
                s->click.hit ? "true" : "false", s->click.screen.x,
                s->click.screen.y, s->click.virtual_point.x,
                s->click.virtual_point.y, s->click.rect.x, s->click.rect.y,
                s->click.rect.width, s->click.rect.height);
    }
}

static bool write_run(const pass_t *pass, char commands[][64], int command_count,
                      const shot_t *shots, int shot_count) {
    const char *path = HOST_OUT "/raylib-m3.4-s4-run.json";
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    simcore_world_t *world = host_build_world_m34();
    if (!world) { fclose(f); return false; }
    /* Der Endzustand wurde im 1280er Pass gespeichert; fuer die Evidenz
       liest der Runner denselben Kern erneut aus. */
    for (int i = 0; i < command_count; ++i) {
        if (strncmp(commands[i], "tick ", 5) == 0) {
            int count = 0; sscanf(commands[i] + 5, "%d", &count);
            simcore_command_t_payload tick = { SIMCORE_CMD_TICK, count, 0, 0, 0 };
            if (count > 0) simcore_dispatch(world, &tick);
        } else if (strncmp(commands[i], "recipe ", 7) == 0) {
            unsigned p = 0, r = 0; sscanf(commands[i] + 7, "%u %u", &p, &r);
            dispatch(world, SIMCORE_CMD_ASSIGN_RECIPE, p, r);
        } else if (strncmp(commands[i], "work ", 5) == 0) {
            unsigned p = 0, s = 0; sscanf(commands[i] + 5, "%u %u", &p, &s);
            dispatch(world, SIMCORE_CMD_ASSIGN_WORK, p, s);
        }
    }
    simcore_knowledge_view_t knowledge = { 0 };
    simcore_provisions_view_t provisions = { 0 };
    simcore_get_knowledge(world, &knowledge);
    simcore_get_provisions(world, &provisions);
    uint32_t known = 0;
    for (size_t i = 0; i < HOST_DISCOVERY_COUNT; ++i) {
        simcore_discovery_view_t view = { 0 };
        simcore_get_discovery(world, (uint32_t)i, &view);
        if (view.id == 4) known = view.known;
    }
    simcore_recipe_view_t recipe = { 0 };
    simcore_get_recipe(world, 14, &recipe);
    fputs("{\n  \"sequence\": \"S4\",\n  \"seed\": ", f);
    fprintf(f, "%llu,\n  \"tick\": %lld,\n  \"day\": %lld,\n  \"hash\": \"%s\",\n"
            "  \"startHash\": \"%s\",\n  \"sequenceFile\": \"host/s4_commands.txt\",\n"
            "  \"state\": \"%s\",\n  \"views\": [\"bedarf\", \"mahlzeit\", \"wissen\"],\n"
            "  \"commands\": [",
            (unsigned long long)HOST_SEED, (long long)pass->tick,
            (long long)pass->day, pass->current_hash, pass->start_hash,
            HOST_OUT "/raylib-m3.4-s4-state.json");
    for (int i = 0; i < command_count; ++i) {
        if (i) fputs(", ", f);
        host_m32_json_text(f, commands[i]);
    }
    fprintf(f, "],\n  \"evidence\": {\"foodStart\": %lld, \"foodEnd\": %lld, "
            "\"fed\": %lld, \"foragingPool\": %lld, \"extractionPool\": %lld, "
            "\"known\": %u, \"recipe14\": %d, \"wood\": %lld, \"pick\": %lld, "
            "\"flint\": %lld, \"stone\": %lld},\n  \"actions\": [\n",
            (long long)pass->food_start,
            (long long)host_total_amount(world, HOST_FOOD_RESOURCE),
            (long long)provisions.fed_milli,
            (long long)knowledge.pools[SIMCORE_DOMAIN_FORAGING - 1],
            (long long)knowledge.pools[SIMCORE_DOMAIN_EXTRACTION - 1],
            known, recipe.unlocked,
            (long long)host_total_amount(world, 1),
            (long long)host_total_amount(world, 15),
            (long long)host_total_amount(world, 3),
            (long long)host_total_amount(world, 2));
    write_actions(f, pass);
    fputs("\n  ],\n  \"shots\": [\n", f);
    write_shots(f, shots, shot_count);
    fputs("\n  ]\n}\n", f);
    fclose(f);
    simcore_destroy(world);
    return true;
}

int host_run_m34_sequence(RenderTexture2D target) {
    char commands[M34_MAX_COMMANDS][64] = { { 0 } };
    int command_count = 0;
    if (!host_m34_read_commands("host/s4_commands.txt", commands, &command_count))
        return 1;
    pass_t passes[M34_RESOLUTIONS];
    memset(passes, 0, sizeof(passes));
    for (int res = 0; res < M34_RESOLUTIONS; ++res) {
        if (!play_pass(resolutions[res][0], resolutions[res][1], target,
                       commands, command_count, &passes[res]))
            return 1;
    }
    for (int res = 1; res < M34_RESOLUTIONS; ++res) {
        if (strcmp(passes[0].current_hash, passes[res].current_hash) != 0
            || passes[0].tick != passes[res].tick
            || passes[0].day != passes[res].day) {
            fprintf(stderr, "BLOCK: S4-Zustand weicht nach Aufloesung ab\n");
            return 1;
        }
    }
    shot_t shots[M34_SHOTS * M34_RESOLUTIONS];
    memset(shots, 0, sizeof(shots));
    int shot_count = 0;
    for (int view = 0; view < M34_SHOTS; ++view)
        for (int res = 0; res < M34_RESOLUTIONS; ++res)
            shots[shot_count++] = passes[res].shots[view];
    if (!write_run(&passes[1], commands, command_count, shots, shot_count))
        return 1;
    printf("M3.4 S4 tick=%lld day=%lld hash=%s\n",
           (long long)passes[1].tick, (long long)passes[1].day,
           passes[1].current_hash);
    for (int i = 0; i < shot_count; ++i)
        printf("M3.4 S4 %s %dx%d pixel=%s\n", shots[i].view,
               shots[i].width, shots[i].height, shots[i].pixel_sha);
    return 0;
}

bool host_m34_sequence_requested(const char *argument) {
    return argument && strcmp(argument, "S4") == 0;
}