/* M3.2: S1/S2 als echte Kernsequenzen, je drei Auswahlansichten in drei
   Auflösungen. Der Host rechnet nichts nach; er liest Commands und Views. */
#include "m32.h"
#include "m32_io.h"
#include "generated_content.h"
#include "session.h"
#include "state_dump.h"
#include "ui_dump.h"
#include "world.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

#define HOST_OUT "docs/09-planning/bilder"
#define MAX_COMMANDS 8
#define SHOT_COUNT 9

typedef struct {
    int64_t food;
    int64_t bush;
    int32_t cycles;
    int32_t progress;
} snapshot_t;

typedef struct {
    int width;
    int height;
    int scale;
    int offset_x;
    int offset_y;
    const char *view;
    host_select_kind_t kind;
    uint32_t id;
    char png[180];
    char ui[180];
    char pixel_sha[65];
    host_click_trace_t click;
} shot_t;

typedef struct {
    const char *sequence;
    const char *command_file;
    const char *run_file;
    const char *state_file;
    uint32_t worker_id;
    snapshot_t start;
    snapshot_t before_work;
    snapshot_t after;
    bool has_before_work;
} run_t;

static const int resolutions[3][2] = {
    { 960, 540 }, { 1280, 720 }, { 1920, 1080 }
};
static const char *views[3] = { "figur", "site", "raum" };
static const host_select_kind_t view_kinds[3] = {
    HOST_SELECT_CITIZEN, HOST_SELECT_SITE, HOST_SELECT_ROOM
};
static const uint32_t view_ids[3] = { 1, 4, 1 };

static const host_site_def_t *site_def(uint32_t id) {
    for (uint32_t i = 0; i < HOST_SITE_COUNT; ++i) {
        if (HOST_SITES[i].id == id) return &HOST_SITES[i];
    }
    return NULL;
}

static int64_t site_stock(const simcore_world_t *world, uint32_t id) {
    const host_site_def_t *site = site_def(id);
    if (!site || site->primary_resource < 0) return 0;
    int64_t value = 0;
    simcore_get_site_resource(world, id, site->primary_resource, &value);
    return value;
}

static bool citizen_state(const simcore_world_t *world, uint32_t id,
                          int32_t *out_cycles, int32_t *out_progress) {
    uint32_t count = 0;
    if (simcore_get_citizen_count(world, &count) != SIMCORE_OK) return false;
    for (uint32_t i = 0; i < count; ++i) {
        simcore_citizen_view_t c = { 0 };
        if (simcore_get_citizen(world, i, &c) != SIMCORE_OK) continue;
        if (c.id == id) {
            if (out_cycles) *out_cycles = c.work_cycles;
            if (out_progress) *out_progress = c.work_progress;
            return true;
        }
    }
    return false;
}

static snapshot_t snapshot(const simcore_world_t *world, uint32_t worker,
                           uint32_t bush_site, uint32_t store_site) {
    snapshot_t s = { 0 };
    s.food = site_stock(world, store_site);
    s.bush = site_stock(world, bush_site);
    citizen_state(world, worker, &s.cycles, &s.progress);
    return s;
}

static uint32_t site_id_by_type(const char *type_key) {
    for (uint32_t i = 0; i < HOST_SITE_COUNT; ++i) {
        if (strcmp(HOST_SITES[i].type_key, type_key) == 0) return HOST_SITES[i].id;
    }
    return 0;
}

static bool execute_commands(simcore_world_t *world,
                             char commands[MAX_COMMANDS][64], int count,
                             run_t *run) {
    int ticks_done = 0;
    uint32_t bush = site_id_by_type("bush");
    uint32_t store = site_id_by_type("store_tent");
    for (int i = 0; i < count; ++i) {
        int value1 = 0, value2 = 0;
        char name[24] = "";
        if (sscanf(commands[i], "%23s %d %d", name, &value1, &value2) < 2) {
            return false;
        }
        if (strcmp(name, "tick") == 0) {
            if (value1 < 1 || !host_advance_ticks(world, &ticks_done, value1)) {
                fprintf(stderr, "BLOCK: tick %d\n", value1);
                return false;
            }
        } else if (strcmp(name, "work") == 0) {
            if (value1 <= 0 || value2 <= 0) return false;
            run->worker_id = (uint32_t)value1;
            run->before_work = snapshot(world, run->worker_id, bush, store);
            run->has_before_work = true;
            simcore_command_t_payload work = {
                SIMCORE_CMD_ASSIGN_WORK, (uint32_t)value1, (uint32_t)value2, 0, 0
            };
            if (simcore_dispatch(world, &work) != SIMCORE_OK) {
                fprintf(stderr, "BLOCK: work %d %d\n", value1, value2);
                return false;
            }
        } else {
            return false;
        }
    }
    return true;
}

static bool write_run(const run_t *run, const char *start_hash,
                      const char *current_hash, int64_t tick, int64_t day,
                      const char *const *commands, int command_count,
                      const shot_t *shots) {
    FILE *f = fopen(run->run_file, "wb");
    if (!f) return false;
    fputs("{\n  \"sequence\": ", f);
    host_m32_json_text(f, run->sequence);
    fprintf(f,
            ",\n  \"seed\": %llu,\n  \"tick\": %lld,\n  \"day\": %lld,\n"
            "  \"hash\": \"%s\",\n  \"startHash\": \"%s\",\n"
            "  \"sequenceFile\": \"%s\",\n  \"state\": \"%s\",\n"
            "  \"commands\": [",
            (unsigned long long)HOST_SEED, (long long)tick, (long long)day,
            current_hash, start_hash, run->command_file, run->state_file);
    for (int i = 0; i < command_count; ++i) {
        if (i) fputs(", ", f);
        host_m32_json_text(f, commands[i]);
    }
    int64_t ration = run->start.food - run->before_work.food;
    int64_t transfer = run->before_work.bush - run->after.bush;
    int64_t meal = run->before_work.food + transfer - run->after.food;
    if (ration < 0) ration = 0;
    if (transfer < 0) transfer = 0;
    if (meal < 0) meal = 0;
    fprintf(f,
            "],\n  \"evidence\": {\"foodStart\": %lld, \"foodBeforeWork\": %lld, "
            "\"foodAfter\": %lld, \"bushBeforeWork\": %lld, \"bushAfter\": %lld, "
            "\"workerId\": %u, \"cyclesBeforeWork\": %d, \"cyclesAfter\": %d, "
            "\"workProgressAfter\": %d, \"workCyclePoints\": 100, "
            "\"rationMilli\": %lld, \"transferMilli\": %lld, \"mealMilli\": %lld},\n"
            "  \"shots\": [\n",
            (long long)run->start.food, (long long)run->before_work.food,
            (long long)run->after.food, (long long)run->before_work.bush,
            (long long)run->after.bush, run->worker_id,
            run->before_work.cycles, run->after.cycles,
            run->after.progress, (long long)ration, (long long)transfer,
            (long long)meal);
    for (int i = 0; i < SHOT_COUNT; ++i) {
        const shot_t *s = &shots[i];
        if (i) fputs(",\n", f);
        fputs("    {\"file\": ", f);
        host_m32_json_text(f, s->png);
        fputs(", \"ui\": ", f);
        host_m32_json_text(f, s->ui);
        fprintf(f,
                ", \"width\": %d, \"height\": %d, \"scale\": %d, "
                "\"offset\": [%d, %d], \"viewport\": \"%dx%d\", "
                "\"pixelSha\": \"%s\", \"view\": ",
                s->width, s->height, s->scale, s->offset_x, s->offset_y,
                480 * s->scale, 270 * s->scale, s->pixel_sha);
        host_m32_json_text(f, s->view);
        fputs(", \"object\": {\"kind\": ", f);
        host_m32_json_text(f, host_select_kind_key(s->kind));
        fprintf(f, ", \"id\": %u}, \"selectionWidget\": \"world.%s.%u\"",
                s->id, host_select_kind_key(s->kind), s->id);
        fputs("}", f);
    }
    fputs("\n  ]\n}\n", f);
    fclose(f);
    return true;
}

static bool click_and_capture(shot_t *shot, simcore_world_t *world,
                              RenderTexture2D target, const char *start,
                              const char *current, const char *sequence,
                              host_selection_t *selection, int64_t tick) {
    host_layout_t layout = host_layout_for(shot->width, shot->height);
    host_selection_t target_selection = { shot->kind, shot->id };
    Rectangle rect = { 0 };
    if (!host_selection_rect(world, &target_selection, &rect)) {
        fprintf(stderr, "BLOCK: Rect world.%s.%u\n",
                host_select_kind_key(shot->kind), shot->id);
        return false;
    }
    Vector2 screen = {
        (float)layout.x + (rect.x + rect.width * 0.5f) * (float)layout.scale,
        (float)layout.y + (rect.y + rect.height * 0.5f) * (float)layout.scale
    };
    host_click_trace_t trace = { 0 };
    if (!host_click(world, layout, screen, selection, &trace)
        || !trace.hit || trace.selected.kind != shot->kind
        || trace.selected.id != shot->id) {
        fprintf(stderr, "BLOCK: Klick world.%s.%u\n",
                host_select_kind_key(shot->kind), shot->id);
        return false;
    }
    shot->click = trace;
    if (!host_capture(target, world, (int)tick, selection, start, current,
                      "M3.2 Auswahl", layout, &shot->click, sequence,
                      shot->png, shot->pixel_sha)) {
        fprintf(stderr, "BLOCK: PNG %s\n", shot->png);
        return false;
    }
    if (!shot->pixel_sha[0]
        || !host_ui_dump_write(shot->ui, tick, current, layout)) {
        fprintf(stderr, "BLOCK: UI-Dump %s\n", shot->ui);
        return false;
    }
    return true;
}

int host_run_sequence(const char *sequence, RenderTexture2D target) {
    run_t run = { 0 };
    run.sequence = sequence;
    if (strcmp(sequence, "S1") == 0) {
        run.command_file = "host/s1_commands.txt";
        run.run_file = HOST_OUT "/raylib-m3.2-s1-run.json";
        run.state_file = HOST_OUT "/raylib-m3.2-s1-state.json";
    } else if (strcmp(sequence, "S2") == 0) {
        run.command_file = "host/s2_commands.txt";
        run.run_file = HOST_OUT "/raylib-m3.2-s2-run.json";
        run.state_file = HOST_OUT "/raylib-m3.2-s2-state.json";
    } else {
        fprintf(stderr, "BLOCK: Sequenz %s\n", sequence);
        return 1;
    }

    char commands[MAX_COMMANDS][64] = { { 0 } };
    int command_count = 0;
    if (!host_m32_read_commands(run.command_file, commands, &command_count)) return 1;

    simcore_world_t *world = host_build_world_m32();
    if (!world) return 1;
    char start_hash[65];
    if (!host_hash_now(world, start_hash)) {
        simcore_destroy(world);
        return 1;
    }
    uint32_t bush = site_id_by_type("bush");
    uint32_t store = site_id_by_type("store_tent");
    run.start = snapshot(world, 1, bush, store);
    if (!execute_commands(world, commands, command_count, &run)) {
        simcore_destroy(world);
        return 1;
    }
    if (!run.has_before_work) {
        run.before_work = snapshot(world, run.worker_id, bush, store);
    }
    run.after = snapshot(world, run.worker_id, bush, store);
    char current_hash[65];
    if (!host_hash_now(world, current_hash)) {
        simcore_destroy(world);
        return 1;
    }
    int64_t tick = 0, day = 0;
    simcore_get_tick(world, &tick);
    simcore_get_day(world, &day);

    shot_t shots[SHOT_COUNT];
    memset(shots, 0, sizeof(shots));
    int shot_index = 0;
    for (int view = 0; view < 3; ++view) {
        for (int res = 0; res < 3; ++res) {
            shot_t *shot = &shots[shot_index++];
            shot->width = resolutions[res][0];
            shot->height = resolutions[res][1];
            host_layout_t layout = host_layout_for(shot->width, shot->height);
            shot->scale = layout.scale;
            shot->offset_x = layout.x;
            shot->offset_y = layout.y;
            shot->view = views[view];
            shot->kind = view_kinds[view];
            shot->id = view_ids[view];
            snprintf(shot->png, sizeof(shot->png),
                     HOST_OUT "/raylib-m3.2-%s-%s-%dx%d.png",
                     strcmp(sequence, "S1") == 0 ? "s1" : "s2",
                     shot->view, shot->width, shot->height);
            snprintf(shot->ui, sizeof(shot->ui),
                     HOST_OUT "/raylib-m3.2-%s-%s-%dx%d-ui.json",
                     strcmp(sequence, "S1") == 0 ? "s1" : "s2",
                     shot->view, shot->width, shot->height);
            host_selection_t selection = { HOST_SELECT_NONE, 0 };
            if (!click_and_capture(shot, world, target, start_hash,
                                   current_hash, sequence, &selection, tick)) {
                simcore_destroy(world);
                return 1;
            }
        }
    }
    /* Letzte Auswahl ist der Raum; der Zustandsdump nennt ihn zusaetzlich. */
    host_selection_t final_selection = { HOST_SELECT_ROOM, 1 };
    const char *command_ptrs[MAX_COMMANDS];
    for (int i = 0; i < command_count; ++i) command_ptrs[i] = commands[i];
    if (!host_write_state_json_ex(run.state_file, world, current_hash,
                                  sequence, command_ptrs,
                                  (uint32_t)command_count, &final_selection)) {
        fprintf(stderr, "BLOCK: State %s\n", run.state_file);
        simcore_destroy(world);
        return 1;
    }
    if (!write_run(&run, start_hash, current_hash, tick, day, command_ptrs,
                   command_count, shots)) {
        fprintf(stderr, "BLOCK: Run %s\n", run.run_file);
        simcore_destroy(world);
        return 1;
    }
    printf("M3.2 %s tick=%lld hash=%s food=%lld bush=%lld\n",
           sequence, (long long)tick, current_hash,
           (long long)run.after.food, (long long)run.after.bush);
    for (int i = 0; i < SHOT_COUNT; ++i) {
        printf("M3.2 %s %s %dx%d scale=%d offset=%d,%d pixel=%s\n",
               sequence, shots[i].view, shots[i].width, shots[i].height,
               shots[i].scale, shots[i].offset_x, shots[i].offset_y,
               shots[i].pixel_sha);
    }
    simcore_destroy(world);
    return 0;
}

bool host_sequence_requested(const char *argument) {
    return argument && (strcmp(argument, "S1") == 0
                        || strcmp(argument, "S2") == 0);
}
