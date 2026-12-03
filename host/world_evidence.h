#ifndef HOST_WORLD_EVIDENCE_H_INCLUDED
#define HOST_WORLD_EVIDENCE_H_INCLUDED

#include <stdbool.h>
#include <stdint.h>

/* P4-Beleg: Fenster, Ablageort und die eine Stelle, die das JSON schreibt.
   Der Schreiber liegt bewusst nicht im Zeichenpfad: die Projektion zeichnet,
   die Belegdatei beschreibt nur, was gezeichnet wurde. */
#define WORLD_W 1280
#define WORLD_H 720
#define WORLD_OUT "docs/09-planning/bilder"
#define WORLD_JSON WORLD_OUT "/raylib-p4-world.json"

typedef struct {
    float zoom;
    float center_x;
    float center_y;
    const char *path;
    const char *name;
} world_shot_t;

bool host_world_write_evidence(const char *before, const char *after,
                               const char *digest, const world_shot_t shots[3],
                               uint32_t selected, float click_world_x,
                               float click_world_y, float click_view_x,
                               float click_view_y);

#endif /* HOST_WORLD_EVIDENCE_H_INCLUDED */
