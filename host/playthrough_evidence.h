#ifndef HOST_PLAYTHROUGH_EVIDENCE_H_INCLUDED
#define HOST_PLAYTHROUGH_EVIDENCE_H_INCLUDED

#include <stdbool.h>
#include <stdint.h>

/* Ein Meilenstein ist ein Bild plus die Zahlen desselben Frames. Der Pfad
   wird beim Schreiben des Bildes gesetzt, nicht vorher geraten. */
typedef struct {
    char name[16];
    char file[64];
    int tick;
    int day;
    uint32_t citizens;
    uint32_t rooms;
    uint32_t regions;
    uint32_t deaths;
    uint32_t arrivals;
} host_pt_milestone_t;

/* Alles, was playthrough.json braucht. Die Struktur ist die Schnittstelle
   zwischen Lauf und Belegschreiber; der Schreiber kennt keinen Weltzustand. */
typedef struct {
    const char *raylib;
    const char *dir;
    const char *player_cells;
    int frames;
    int aktionen;
    int shots;
    int ticks;
    uint32_t citizens;
    uint32_t regions;
    uint32_t rooms;
    uint32_t rooms_initial;
    uint32_t pause_citizens;
    uint32_t pause_regions;
    uint32_t pause_rooms;
    uint32_t pause_hungry;
    uint32_t pause_deaths;
    uint32_t pause_arrivals;
    uint32_t deaths_start;
    uint32_t deaths_run;
    uint32_t arrivals_start;
    uint32_t arrivals_run;
    int pause_frame;
    int pa_tick;
    int pa_ende;
    int day_at_pause;
    int year_at_pause;
    int month_at_pause;
    int dom_at_pause;
    int hour_at_pause;
    int minute_at_pause;
    int ticks_after_resume;
    int restart_tick;
    bool paused_stable;
    bool resumed;
    bool restart_ok;
    bool screenshots_ok;
    int fehler;
    host_pt_milestone_t milestones[3];
    int milestone_count;
} host_pt_evidence_t;

/* Schreibt playthrough.json und die PASS/FAIL-Zeile; Rueckgabe ist die
   Fehlerzahl, damit der Aufrufer sie unveraendert weiterreichen kann. */
int host_playthrough_write_evidence(const host_pt_evidence_t *e);

#endif /* HOST_PLAYTHROUGH_EVIDENCE_H_INCLUDED */
