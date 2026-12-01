/* Pause/Neustart/Beenden als eigener Zustand. Im Testlauf --ux-flow schickt
   host_play_flow_step pro Frame echte PlayAutomationEvent-Events in die
   laufende Schleife und misst die Wirkung am Tick-Zaehler. Die Typnummern
   1/2 sind INPUT_KEY_UP/DOWN aus raylib 5.5. */
#include "play_flow.h"
#include "host_input.h"
#include "playthrough.h"
#include "world.h"

#include <stdio.h>
#include <string.h>

#define FLOW_JSON "docs/09-planning/bilder/ux-flow.json"

typedef struct {
    int frame;
    int key;
    bool down;
} flow_event_t;

static const flow_event_t EVENTS[] = {
    { 5, KEY_P, true }, { 6, KEY_P, false },
    { 15, KEY_P, true }, { 16, KEY_P, false },
    { 30, KEY_F2, true }, { 31, KEY_F2, false },
    { 40, KEY_ESCAPE, true },
};

static bool test_mode = false;
static int last_fehler = 0;

bool host_play_flow_test(void) { return test_mode; }
int host_play_flow_fehler(void) { return last_fehler; }
void host_play_flow_enable_test(void) { test_mode = true; }

void host_play_flow_init(host_play_flow_t *flow) {
    memset(flow, 0, sizeof(*flow));
    flow->pause_frame = -1;
    flow->resume_frame = -1;
    flow->restart_frame = -1;
    flow->quit_frame = -1;
}

static void inject(int frame) {
    for (size_t i = 0; i < sizeof(EVENTS) / sizeof(EVENTS[0]); ++i) {
        if (EVENTS[i].frame != frame) continue;
        AutomationEvent event = { 0 };
        event.type = EVENTS[i].down ? 2u : 1u;
        event.params[0] = EVENTS[i].key;
        PlayAutomationEvent(event);
    }
}

static void write_evidence(host_play_flow_t *flow) {
    bool stable = flow->ticks_at_pause == flow->ticks_pause_end;
    bool resumed = flow->ticks_after_resume > flow->ticks_at_pause;
    bool restart = flow->restart_tick == 0 && !flow->restart_paused;
    bool quit = flow->quit_frame >= 0;
    int fehler = !stable + !resumed + !restart + !quit;
    last_fehler = fehler;
    FILE *file = fopen(FLOW_JSON, "wb");
    if (file) {
        fprintf(file, "{\n  \"slice\": \"UX-Flow\",\n  \"raylib\": \"%s\",\n"
                "  \"pauseFrame\": %d,\n  \"resumeFrame\": %d,\n"
                "  \"restartFrame\": %d,\n  \"quitFrame\": %d,\n"
                "  \"ticksAtPause\": %d,\n  \"ticksPauseEnd\": %d,\n"
                "  \"ticksAfterResume\": %d,\n  \"restartTick\": %d,\n"
                "  \"restartPaused\": %s,\n  \"pausedStable\": %s,\n"
                "  \"resumed\": %s,\n  \"restartOk\": %s,\n  \"quit\": %s,\n"
                "  \"checks\": 4,\n  \"fehler\": %d\n}\n",
                RAYLIB_VERSION, flow->pause_frame, flow->resume_frame,
                flow->restart_frame, flow->quit_frame, flow->ticks_at_pause,
                flow->ticks_pause_end, flow->ticks_after_resume,
                flow->restart_tick, flow->restart_paused ? "true" : "false",
                stable ? "true" : "false", resumed ? "true" : "false",
                restart ? "true" : "false", quit ? "true" : "false", fehler);
        fclose(file);
    }
    fprintf(stderr, "UX-FLOW %s %d/4 (Pause %d->%d, Resume %d, F2 %d, ESC %d)\n",
            fehler ? "FAIL" : "PASS", 4 - fehler, flow->ticks_at_pause,
            flow->ticks_pause_end, flow->ticks_after_resume,
            flow->restart_tick, flow->quit_frame);
}

bool host_play_flow_step(host_play_flow_t *flow, simcore_world_t **world,
                         int *ticks) {
    if (host_playthrough_active()) return host_playthrough_step(flow, world, ticks);
    if (test_mode) inject(flow->frame);
    if (host_input_key(KEY_P)) {
        flow->paused = !flow->paused;
        if (flow->paused) {
            flow->pause_frame = flow->frame;
            flow->ticks_at_pause = *ticks;
        } else {
            flow->resume_frame = flow->frame;
        }
    }
    if (host_input_key(KEY_F2)) {
        simcore_destroy(*world);
        *world = host_build_world();
        *ticks = 0;
        flow->paused = false;
        flow->restart_frame = flow->frame;
        flow->restart_tick = *ticks;
        flow->restart_paused = flow->paused;
    }
    if (host_input_key(KEY_ESCAPE)) {
        flow->quit = true;
        flow->quit_frame = flow->frame;
    }
    if (flow->paused && flow->pause_frame >= 0
        && flow->frame == flow->pause_frame + 5) {
        flow->ticks_pause_end = *ticks;
    }
    if (!flow->paused && flow->resume_frame >= 0
        && flow->frame == flow->resume_frame + 10) {
        flow->ticks_after_resume = *ticks;
    }
    ++flow->frame;
    if (flow->quit || (test_mode && flow->frame > 50)) {
        if (test_mode) write_evidence(flow);
        return false;
    }
    return true;
}
