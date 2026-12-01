/* Belegschreiber des sichtbaren Langzeit-Playthroughs: Zustand und die drei
   Meilensteine (Tag 0, Laufmitte, Pause) als JSON. Reine Ausgabe. */
#include "playthrough_evidence.h"
#include "generated_content.h"

#include <stdio.h>
#include <stdlib.h>

static const char *pt_evidence_json(void) {
    const char *wert = getenv("HOST_PT_JSON");
    return wert && *wert ? wert : "docs/09-planning/bilder/playthrough.json";
}

static double sim_seconds(int ticks) {
    return (double)ticks * HOST_TICK_MINUTES * 60.0;
}

static void json_pfad(FILE *file, const char *pfad) {
    for (; *pfad; ++pfad) {
        if (*pfad == '\\' || *pfad == '"') fputc('\\', file);
        fputc(*pfad, file);
    }
}

int host_playthrough_write_evidence(const host_pt_evidence_t *e) {
    if (!e) return 1;
    FILE *file = fopen(pt_evidence_json(), "wb");
    if (!file) return 1;
    fprintf(file, "{\n  \"slice\": \"Playthrough\",\n  \"raylib\": \"%s\",\n"
            "  \"simSeconds\": %.1f,\n  \"frames\": %d,\n"
            "  \"aktionen\": %d,\n  \"screenshots\": %d,\n"
            "  \"ticks\": %d,\n  \"citizens\": %u,\n  \"regions\": %u,\n"
            "  \"rooms\": %u,\n  \"roomsInitial\": %u,\n"
            "  \"citizensAtPause\": %u,\n  \"regionsAtPause\": %u,\n"
            "  \"roomsAtPause\": %u,\n  \"hungryAtPause\": %u,\n"
            "  \"deathsAtPause\": %u,\n  \"arrivalsAtPause\": %u,\n"
            "  \"playerCells\": \"%s\",\n  \"pauseFrame\": %d,\n"
            "  \"ticksAtPause\": %d,\n  \"ticksPauseEnd\": %d,\n"
            "  \"dayAtPause\": %d,\n  \"yearAtPause\": %d,\n"
            "  \"monthAtPause\": %d,\n  \"dayOfMonthAtPause\": %d,\n"
            "  \"hourAtPause\": %d,\n  \"minuteAtPause\": %d,\n"
            "  \"deathsStart\": %u,\n  \"deathsRun\": %u,\n"
            "  \"arrivalsStart\": %u,\n  \"arrivalsRun\": %u,\n"
            "  \"simSecondsAtPause\": %.1f,\n  \"ticksAfterResume\": %d,\n"
            "  \"restartTick\": %d,\n  \"pausedStable\": %s,\n"
            "  \"resumed\": %s,\n  \"restartOk\": %s,\n"
            "  \"screenshotsOk\": %s,\n",
            e->raylib ? e->raylib : "", sim_seconds(e->ticks), e->frames,
            e->aktionen, e->shots, e->ticks, e->citizens, e->regions,
            e->rooms, e->rooms_initial, e->pause_citizens, e->pause_regions,
            e->pause_rooms, e->pause_hungry, e->pause_deaths,
            e->pause_arrivals, e->player_cells ? e->player_cells : "",
            e->pause_frame, e->pa_tick, e->pa_ende, e->day_at_pause,
            e->year_at_pause, e->month_at_pause, e->dom_at_pause,
            e->hour_at_pause, e->minute_at_pause, e->deaths_start,
            e->deaths_run, e->arrivals_start, e->arrivals_run,
            sim_seconds(e->pa_tick), e->ticks_after_resume, e->restart_tick,
            e->paused_stable ? "true" : "false",
            e->resumed ? "true" : "false",
            e->restart_ok ? "true" : "false",
            e->screenshots_ok ? "true" : "false");
    fprintf(file, "  \"milestones\": [\n");
    for (int i = 0; i < e->milestone_count && i < 3; ++i) {
        const host_pt_milestone_t *m = &e->milestones[i];
        fprintf(file, "    {\"name\": \"%s\", \"file\": \"%s\", \"tick\": %d, "
                "\"day\": %d, \"citizens\": %u, \"rooms\": %u, "
                "\"regions\": %u, \"deaths\": %u, \"arrivals\": %u}%s\n",
                m->name, m->file, m->tick, m->day, m->citizens, m->rooms,
                m->regions, m->deaths, m->arrivals,
                i + 1 < e->milestone_count ? "," : "");
    }
    fprintf(file, "  ],\n  \"fehler\": %d,\n  \"ordner\": \"", e->fehler);
    json_pfad(file, e->dir ? e->dir : "");
    fprintf(file, "\"\n}\n");
    fclose(file);
    fprintf(stderr, "PLAYTHROUGH %s %d/4 (Aktionen %d, Bilder %d, Ticks %d, "
            "Meilensteine %d, Pause %d->%d, Weiter %d, F2 %d)\n",
            e->fehler ? "FAIL" : "PASS", 4 - e->fehler, e->aktionen, e->shots,
            e->ticks, e->milestone_count, e->pa_tick, e->pa_ende,
            e->ticks_after_resume, e->restart_tick);
    return e->fehler;
}
