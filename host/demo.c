/* M3-Demo: P2 waehlen, Arbeit #4 setzen, zwei Tage ueber das ABI fahren.
   Schreibt drei Frames und die Laufzeitdaten; keine Simulationsregel. */
#include "raylib.h"
#include "simcore.h"
#include "generated_content.h"
#include "demo.h"
#include "session.h"
#include "view.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#define HOST_OUT "docs/09-planning/bilder"
#define HOST_SHOT_SHELL HOST_OUT "/raylib-m3-shell.png"
#define HOST_SHOT_INTERACTION HOST_OUT "/raylib-m3-interaction.png"
#define HOST_SHOT_EVENTS HOST_OUT "/raylib-m3-events.png"
#define HOST_RUN HOST_OUT "/raylib-m3-run.json"
#define HOST_CLICKS 2
#define HOST_LAYOUT_CHECKS 3

typedef struct {
    int width, height;
    int scale, offset_x, offset_y;
    float virtual_x, virtual_y;
    float mapped_x, mapped_y;
} layout_check_t;

static layout_check_t layout_check(int width, int height, Vector2 point) {
    layout_check_t check = { width, height, 0, 0, 0,
                             point.x, point.y, 0, 0 };
    host_layout_t layout = host_layout_for(width, height);
    check.scale = layout.scale;
    check.offset_x = layout.x;
    check.offset_y = layout.y;
    Vector2 screen = {
        (float)layout.x + point.x * (float)layout.scale,
        (float)layout.y + point.y * (float)layout.scale
    };
    Vector2 mapped = { 0 };
    if (host_screen_to_virtual(screen, layout, &mapped)) {
        check.mapped_x = mapped.x;
        check.mapped_y = mapped.y;
    }
    return check;
}

static bool write_run_json(simcore_world_t *world, int ticks_done,
                           const char *start_hash, const char *mid_hash,
                           const char *end_hash, uint32_t selected,
                           int32_t workplace, uint32_t event_count,
                           const simcore_event_view_t *event,
                           const host_click_record_t clicks[HOST_CLICKS],
                           const layout_check_t checks[HOST_LAYOUT_CHECKS],
                           host_layout_t layout) {
    int64_t end_tick = 0;
    int64_t end_day = 0;
    uint32_t citizens = 0;
    uint32_t sites = 0;
    simcore_get_tick(world, &end_tick);
    simcore_get_day(world, &end_day);
    simcore_get_citizen_count(world, &citizens);
    simcore_get_site_count(world, &sites);
    simcore_status_view_t status = { 0 };
    simcore_get_status(world, &status);
    FILE *f = fopen(HOST_RUN, "wb");
    if (!f) {
        fprintf(stderr, "BLOCK: m3-run.json nicht schreibbar\n");
        return false;
    }
    fprintf(f,
            "{\n"
            "  \"sequence\": \"M3\",\n"
            "  \"seed\": %llu,\n"
            "  \"ticks\": %d,\n"
            "  \"startTick\": 0,\n"
            "  \"endTick\": %lld,\n"
            "  \"startDay\": 0,\n"
            "  \"endDay\": %lld,\n"
            "  \"citizens\": %u,\n"
            "  \"siteCount\": %u,\n"
            "  \"selected\": %u,\n"
            "  \"workplace\": %d,\n"
            "  \"eventCount\": %u,\n"
            "  \"eventKind\": %d,\n"
            "  \"eventRegion\": %d,\n"
            "  \"eventTick\": %lld,\n"
            "  \"gameOver\": %d,\n"
            "  \"startHash\": \"%s\",\n"
            "  \"midHash\": \"%s\",\n"
            "  \"endHash\": \"%s\",\n"
            "  \"sequenceFile\": \"host/m3_commands.txt\",\n"
            "  \"screenshotShell\": \"%s\",\n"
            "  \"screenshotInteraction\": \"%s\",\n"
            "  \"screenshotEvents\": \"%s\",\n"
            "  \"renderTarget\": \"480x270\",\n"
            "  \"window\": \"%dx%d\",\n"
            "  \"scale\": %d,\n"
            "  \"offsetX\": %d,\n"
            "  \"offsetY\": %d,\n"
            "  \"viewport\": \"%dx%d\",\n"
            "  \"tickClicks\": %d,\n"
            "  \"layoutChecks\": [\n"
            "    {\"window\": \"%dx%d\", \"scale\": %d, "
            "\"offset\": [%d, %d], \"virtual\": [%.1f, %.1f], "
            "\"mapped\": [%.2f, %.2f]},\n"
            "    {\"window\": \"%dx%d\", \"scale\": %d, "
            "\"offset\": [%d, %d], \"virtual\": [%.1f, %.1f], "
            "\"mapped\": [%.2f, %.2f]},\n"
            "    {\"window\": \"%dx%d\", \"scale\": %d, "
            "\"offset\": [%d, %d], \"virtual\": [%.1f, %.1f], "
            "\"mapped\": [%.2f, %.2f]}\n"
            "  ],\n"
            "  \"clicks\": [\n"
            "    {\"target\": \"P2\", \"virtual\": [%.1f, %.1f], "
            "\"screen\": [%.1f, %.1f]},\n"
            "    {\"target\": \"#%u\", \"virtual\": [%.1f, %.1f], "
            "\"screen\": [%.1f, %.1f]}\n"
            "  ],\n"
            "  \"ui\": \"Status/Auswahl/Arbeit/Ereignisse aus simcore_*\"\n"
            "}\n",
            (unsigned long long)HOST_SEED, ticks_done, (long long)end_tick,
            (long long)end_day, citizens, sites, selected, workplace,
            event_count, event ? event->kind : 0, event ? event->region : 0,
            event ? (long long)event->tick : 0LL, status.game_over,
            start_hash, mid_hash, end_hash, HOST_SHOT_SHELL,
            HOST_SHOT_INTERACTION, HOST_SHOT_EVENTS,
            layout.screen_w, layout.screen_h, layout.scale, layout.x, layout.y,
            layout.width, layout.height, HOST_M3_CLICKS,
            checks[0].width, checks[0].height, checks[0].scale,
            checks[0].offset_x, checks[0].offset_y,
            checks[0].virtual_x, checks[0].virtual_y,
            checks[0].mapped_x, checks[0].mapped_y,
            checks[1].width, checks[1].height, checks[1].scale,
            checks[1].offset_x, checks[1].offset_y,
            checks[1].virtual_x, checks[1].virtual_y,
            checks[1].mapped_x, checks[1].mapped_y,
            checks[2].width, checks[2].height, checks[2].scale,
            checks[2].offset_x, checks[2].offset_y,
            checks[2].virtual_x, checks[2].virtual_y,
            checks[2].mapped_x, checks[2].mapped_y,
            clicks[0].virtual_x, clicks[0].virtual_y,
            clicks[0].screen_x, clicks[0].screen_y,
            HOST_M3_WORK_SITE,
            clicks[1].virtual_x, clicks[1].virtual_y,
            clicks[1].screen_x, clicks[1].screen_y);
    fclose(f);
    return true;
}

int host_run_demo(simcore_world_t *world, RenderTexture2D target,
                  host_layout_t layout) {
    int ticks_done = 0;
    uint32_t selected = 0;
    char start[65], mid[65], end[65], current[65];
    char notice[64] = "M3 Start";
    if (!host_hash_now(world, start)) return 1;
    snprintf(current, sizeof(current), "%s", start);
    if (!host_capture(target, world, ticks_done, selected, start, current,
                      notice, layout, HOST_SHOT_SHELL)) {
        fprintf(stderr, "BLOCK: M3-Shell-PNG\n");
        return 1;
    }

    host_click_record_t clicks[HOST_CLICKS] = { 0 };
    if (!host_click_virtual(world, &ticks_done, layout, host_citizen_center(2),
                            &clicks[0], notice, sizeof(notice))) {
        fprintf(stderr, "BLOCK: P2-Klick wurde nicht erkannt\n");
        return 1;
    }
    selected = host_selected_citizen(world);
    if (selected != HOST_M3_WORK_CITIZEN) {
        fprintf(stderr, "BLOCK: falsche Auswahl nach P2-Klick\n");
        return 1;
    }
    if (!host_click_virtual(world, &ticks_done, layout,
                            host_work_center(HOST_M3_WORK_SITE), &clicks[1],
                            notice, sizeof(notice))) {
        fprintf(stderr, "BLOCK: Arbeits-Klick wurde nicht erkannt\n");
        return 1;
    }
    if (!host_hash_now(world, mid)) return 1;
    snprintf(current, sizeof(current), "%s", mid);
    if (!host_capture(target, world, ticks_done, selected, start, current,
                      notice, layout, HOST_SHOT_INTERACTION)) {
        fprintf(stderr, "BLOCK: M3-Interaktions-PNG\n");
        return 1;
    }

    for (int i = 0; i < HOST_M3_CLICKS; ++i) {
        if (!host_click_virtual(world, &ticks_done, layout,
                                host_step12_center(), NULL, notice,
                                sizeof(notice))) {
            fprintf(stderr, "BLOCK: +12-Klick %d wurde nicht erkannt\n", i + 1);
            return 1;
        }
    }
    if (ticks_done != HOST_M3_TICKS) {
        fprintf(stderr, "BLOCK: M3-Tickzahl %d statt %d\n", ticks_done,
                HOST_M3_TICKS);
        return 1;
    }
    selected = host_selected_citizen(world);
    if (selected != HOST_M3_WORK_CITIZEN) {
        fprintf(stderr, "BLOCK: Auswahl hat die zwei Tage nicht ueberlebt\n");
        return 1;
    }
    simcore_citizen_view_t citizen = { 0 };
    if (simcore_get_citizen(world, selected - 1, &citizen) != SIMCORE_OK
        || citizen.workplace != HOST_M3_WORK_SITE) {
        fprintf(stderr, "BLOCK: Arbeitsplatz nach zwei Tagen falsch\n");
        return 1;
    }

    uint32_t event_count = 0;
    simcore_event_view_t event = { 0 };
    if (simcore_get_event_count(world, &event_count) != SIMCORE_OK
        || event_count == 0
        || simcore_get_event(world, 0, &event) != SIMCORE_OK) {
        fprintf(stderr, "BLOCK: kein Ereignis aus dem Kern nach zwei Tagen\n");
        return 1;
    }
    snprintf(notice, sizeof(notice), "2 Tage ausgefuehrt");
    if (!host_hash_now(world, end)) return 1;
    snprintf(current, sizeof(current), "%s", end);
    if (!host_capture(target, world, ticks_done, selected, start, current,
                      notice, layout, HOST_SHOT_EVENTS)) {
        fprintf(stderr, "BLOCK: M3-Ereignis-PNG\n");
        return 1;
    }
    layout_check_t checks[HOST_LAYOUT_CHECKS] = {
        layout_check(960, 540, host_work_center(HOST_M3_WORK_SITE)),
        layout_check(1280, 720, host_work_center(HOST_M3_WORK_SITE)),
        layout_check(1920, 1080, host_work_center(HOST_M3_WORK_SITE))
    };
    if (!write_run_json(world, ticks_done, start, mid, end, selected,
                        (int32_t)citizen.workplace, event_count, &event,
                        clicks, checks, layout)) {
        return 1;
    }
    printf("M3 startHash=%s\nM3 midHash=%s\nM3 endHash=%s\n"
           "M3 ticks=%d selected=%u workplace=%u events=%u "
           "scale=%d viewport=%dx%d offset=%d,%d\n",
           start, mid, end, ticks_done, selected, citizen.workplace,
           event_count, layout.scale, layout.width, layout.height, layout.x,
           layout.y);
    return 0;
}
