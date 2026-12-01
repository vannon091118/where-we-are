/* Sichtbarer Langzeit-Playthrough: 900 Frames, ein Frame ein Tag, zehn
   Nutzeraktionen, Screenshots je Meilenstein und JSON-Evidenz. */
#include "playthrough.h"
#include "generated_content.h"
#include "playthrough_evidence.h"
#include "host_input.h"
#include "rlgl.h"
#include "world.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define PT_MKDIR(path) _mkdir(path)
#else
#define PT_MKDIR(path) mkdir(path, 0777)
#endif

#define PT_DEFAULT_DIR "docs/09-planning/bilder/playthrough"
#define PT_END 900
#define PT_PAUSE 600
#define PT_RESUME 720
#define PT_RESTART 810

typedef struct {
    int frame;
    unsigned int type;
    int key;
    const char *name;
} pt_event_t;

static const pt_event_t EVENTS[] = {
    { 75, 2u, KEY_E, "events" }, { 77, 1u, KEY_E, NULL },
    { 150, 2u, KEY_R, "rezepte" }, { 152, 1u, KEY_R, NULL },
    { 225, 2u, KEY_DOWN, "rezept-weiter" }, { 227, 1u, KEY_DOWN, NULL },
    { 299, 2u, KEY_R, "rezept-zu" }, { 301, 1u, KEY_R, NULL },
    { 300, 2u, KEY_ENTER, "mitte" }, { 302, 1u, KEY_ENTER, NULL },
    { 450, 8u, -8, "zoom" },
    { 525, 2u, KEY_W, "pan" }, { 526, 1u, KEY_W, NULL },
    { PT_PAUSE, 2u, KEY_P, "pause" }, { PT_PAUSE + 2, 1u, KEY_P, NULL },
    { PT_RESUME, 2u, KEY_P, NULL }, { PT_RESUME + 2, 1u, KEY_P, NULL },
    { PT_RESUME + 30, 1u, 0, "weiter" },
    { PT_RESTART, 2u, KEY_F2, "neustart" }, { PT_RESTART + 2, 1u, KEY_F2, NULL },
};

typedef struct {
    bool shot_pending;
    char shot_name[32];
    int shot_tick;
    int shot_frame;
    int shots;
    int aktionen;
    int pa_tick;
    int pa_ende;
    int nach_resume;
    int restart_tick;
    bool restart_paused;
    bool restarted;
    bool restart_fresh;
    uint32_t start_rooms;
    uint32_t pause_citizens;
    uint32_t pause_regions;
    uint32_t pause_rooms;
    uint32_t pause_hungry;
    uint32_t pause_deaths;
    uint32_t pause_arrivals;
    uint32_t start_deaths;
    uint32_t start_arrivals;
    uint32_t deaths_run;
    uint32_t arrivals_run;
    char pause_cells[96];
    host_pt_milestone_t milestones[3];
    int milestone_count;
} pt_state_t;

static bool active = false;
static int ticks_per_frame = 0;

static const char *pt_dir(void) {
    const char *wert = getenv("HOST_PT_DIR");
    return wert && *wert ? wert : PT_DEFAULT_DIR;
}
static bool cpu_enabled = false;
static pt_state_t state;
static int last_fehler = 0, schreib_fehler = 0;
bool host_playthrough_active(void) { return active; }
void host_playthrough_set_ticks_per_frame(int ticks) {
    ticks_per_frame = ticks > 0 ? ticks : 0;
}

void host_playthrough_set_cpu(int on) { cpu_enabled = on != 0; }

int host_playthrough_fehler(void) { return last_fehler; }

void host_playthrough_enable(void) {
    if (!active) {
        memset(&state, 0, sizeof(state));
        active = true;
        host_playthrough_cpu_reset();
        host_play_flow_enable_test();
        PT_MKDIR("docs/09-planning/bilder");
        PT_MKDIR(pt_dir());
    }
}

static void inject(unsigned int type, int key) {
    AutomationEvent event = { 0 };
    event.type = type;
    event.params[type == 8u ? 1 : 0] = key;
    PlayAutomationEvent(event);
}

static void request_shot(const char *name, int frame, int tick) {
    state.shot_pending = true;
    state.shot_tick = tick;
    state.shot_frame = frame;
    snprintf(state.shot_name, sizeof(state.shot_name), "%s", name);
}

static uint32_t player_regions(const simcore_world_t *world) {
    if (!world) return 0;
    uint32_t regions = 0, count = 0;
    simcore_get_region_count(world, &count);
    for (uint32_t r = 0; r < count; ++r) {
        simcore_region_view_t region = { 0 };
        if (simcore_get_region(world, r, &region) == SIMCORE_OK
            && region.faction == SIMCORE_FACTION_PLAYER) ++regions;
    }
    return regions;
}

static void record_milestone(const char *name, simcore_world_t *world,
                             int tick) {
    if (!world || state.milestone_count >= 3) return;
    host_pt_milestone_t *m = &state.milestones[state.milestone_count++];
    snprintf(m->name, sizeof(m->name), "%s", name);
    m->tick = tick;
    m->day = tick / HOST_TICKS_PER_DAY;
    simcore_get_citizen_count(world, &m->citizens);
    simcore_get_room_count(world, &m->rooms);
    m->regions = player_regions(world);
    simcore_provisions_view_t p = { 0 };
    simcore_get_provisions(world, &p);
    m->deaths = p.deaths;
    m->arrivals = p.arrivals;
}

/* Tag 0 wird vor dem ersten Tick gezeichnet; sonst zeigt der erste Frame
   bereits Tag 1 und der Beleg waere falsch beschriftet. */
void host_playthrough_day0(simcore_world_t *world) {
    if (!active) return;
    record_milestone("tag0", world, 0);
    request_shot("tag0", 0, 0);
}

static void write_evidence(simcore_world_t *world, int ticks) {
    host_pt_evidence_t e;
    memset(&e, 0, sizeof(e));
    e.raylib = RAYLIB_VERSION; e.dir = pt_dir();
    e.player_cells = state.pause_cells; e.frames = PT_END;
    e.aktionen = state.aktionen; e.shots = state.shots; e.ticks = ticks;
    e.citizens = state.pause_citizens;
    e.regions = state.pause_regions;
    e.rooms = state.pause_rooms;
    if (world && e.citizens == 0) {
        simcore_get_citizen_count(world, &e.citizens);
        e.regions = player_regions(world);
        simcore_get_room_count(world, &e.rooms);
    }
    e.rooms_initial = state.start_rooms; e.pause_citizens = state.pause_citizens;
    e.pause_regions = state.pause_regions; e.pause_rooms = state.pause_rooms;
    e.pause_hungry = state.pause_hungry; e.pause_deaths = state.pause_deaths;
    e.pause_arrivals = state.pause_arrivals; e.deaths_start = state.start_deaths;
    e.deaths_run = state.deaths_run; e.arrivals_start = state.start_arrivals;
    e.arrivals_run = state.arrivals_run; e.pause_frame = PT_PAUSE;
    e.pa_tick = state.pa_tick; e.pa_ende = state.pa_ende;
    int day = (int)((int64_t)state.pa_tick / HOST_TICKS_PER_DAY);
    e.day_at_pause = day; e.year_at_pause = day / 360 + 1;
    e.month_at_pause = (day % 360) / 30 + 1; e.dom_at_pause = day % 30 + 1;
    int rest = (int)((int64_t)state.pa_tick % HOST_TICKS_PER_DAY);
    e.hour_at_pause = rest * HOST_TICK_MINUTES / 60;
    e.minute_at_pause = rest * HOST_TICK_MINUTES % 60;
    e.ticks_after_resume = state.nach_resume; e.restart_tick = state.restart_tick;
    e.paused_stable = state.pa_tick > 0 && state.pa_ende == state.pa_tick;
    e.resumed = state.nach_resume > state.pa_tick;
    e.restart_ok = state.restarted && state.restart_fresh
        && !state.restart_paused;
    e.screenshots_ok = state.shots == state.aktionen + 1;
    e.fehler = !e.paused_stable + !e.resumed + !e.restart_ok
        + !e.screenshots_ok + (schreib_fehler > 0);
    e.milestone_count = state.milestone_count;
    memcpy(e.milestones, state.milestones, sizeof(e.milestones));
    last_fehler = host_playthrough_write_evidence(&e);
}

bool host_playthrough_step(host_play_flow_t *flow, simcore_world_t **world,
                           int *ticks) {
    if (flow->frame == 0) {
        simcore_get_room_count(*world, &state.start_rooms);
        simcore_provisions_view_t prov0 = { 0 };
        if (simcore_get_provisions(*world, &prov0) == SIMCORE_OK) {
            state.start_deaths = prov0.deaths;
            state.start_arrivals = prov0.arrivals;
        }
    }
    if (!flow->paused && ticks_per_frame > 0) {
        if (simcore_tick(*world, ticks_per_frame) != SIMCORE_OK) {
            write_evidence(*world, *ticks);
            flow->quit = true;
            return false;
        }
        *ticks += ticks_per_frame;
    }
    if (cpu_enabled && !flow->paused) host_playthrough_cpu_step(*world);
    for (size_t i = 0; i < sizeof(EVENTS) / sizeof(EVENTS[0]); ++i) {
        if (EVENTS[i].frame != flow->frame) continue;
        inject(EVENTS[i].type, EVENTS[i].key);
        if (EVENTS[i].name) {
            ++state.aktionen;
            request_shot(EVENTS[i].name, flow->frame, *ticks);
        }
    }
    if (flow->frame == 300) record_milestone("mitte", *world, *ticks);
    if (flow->frame == PT_PAUSE) {
        flow->paused = true;
        record_milestone("pause", *world, *ticks);
        state.pa_tick = *ticks;
        simcore_get_citizen_count(*world, &state.pause_citizens);
        state.pause_regions = player_regions(*world);
        simcore_get_room_count(*world, &state.pause_rooms);
        simcore_provisions_view_t prov = { 0 };
        simcore_get_provisions(*world, &prov);
        state.pause_hungry = prov.hungry;
        state.pause_deaths = prov.deaths;
        state.pause_arrivals = prov.arrivals;
        state.deaths_run = prov.deaths >= state.start_deaths
            ? prov.deaths - state.start_deaths : 0;
        state.arrivals_run = prov.arrivals >= state.start_arrivals
            ? prov.arrivals - state.start_arrivals : 0;
        state.pause_cells[0] = '\0';
        uint32_t count = 0;
        simcore_get_region_count(*world, &count);
        for (uint32_t r = 0; r < count; ++r) {
            simcore_region_view_t region = { 0 };
            if (simcore_get_region(*world, r, &region) != SIMCORE_OK) continue;
            if (region.faction != SIMCORE_FACTION_PLAYER) continue;
            size_t used = strlen(state.pause_cells);
            snprintf(state.pause_cells + used,
                     sizeof(state.pause_cells) - used, "%s%u:%d:%d",
                     used ? ";" : "", region.id, region.col, region.row);
        }
    }
    if (flow->frame == PT_PAUSE + 60) state.pa_ende = *ticks;
    if (flow->frame == PT_RESUME) flow->paused = false;
    if (flow->frame == PT_RESTART) {
        simcore_destroy(*world);
        *world = host_build_world();
        *ticks = 0;
        flow->paused = false;
        state.restart_tick = *ticks;
        state.restart_paused = flow->paused;
        state.restarted = true;
        host_playthrough_cpu_reset();
        simcore_get_room_count(*world, &state.start_rooms);
        int64_t fresh_day = -1; uint32_t fresh_citizens = 0;
        simcore_get_day(*world, &fresh_day);
        simcore_get_citizen_count(*world, &fresh_citizens);
        state.restart_fresh = fresh_day == 0 && fresh_citizens > 0;
    }
    if (flow->frame == PT_RESTART - 30) state.nach_resume = *ticks;
    ++flow->frame;
    if (flow->frame > PT_END) {
        write_evidence(*world, *ticks);
        flow->quit = true;
        return false;
    }
    return true;
}

void host_playthrough_capture(void) {
    if (!active || !state.shot_pending) return;
    char name[64], path[160];
    snprintf(name, sizeof(name), "pt-%02d-%s.png", state.shots + 1, state.shot_name);
    snprintf(path, sizeof(path), "%s/%s", pt_dir(), name);
    rlDrawRenderBatchActive();
    TakeScreenshot(name);
    remove(path);
    if (rename(name, path) != 0) { ++schreib_fehler; printf("BLOCK: Bild %s\n", path); }
    FILE *file = fopen(path, "rb");
    if (file) {
        fseek(file, 0, SEEK_END);
        long size = ftell(file);
        fclose(file);
        if (size > 1000) {
            ++state.shots;
            for (int i = 0; i < state.milestone_count; ++i) {
                if (strcmp(state.milestones[i].name, state.shot_name) == 0) {
                    snprintf(state.milestones[i].file,
                             sizeof(state.milestones[i].file), "%s", name);
                }
            }
            printf("PLAYTHROUGH Bild %02d %s (Tick %d)\n", state.shots, path,
                   state.shot_tick);
        }
    }
    state.shot_pending = false;
}
