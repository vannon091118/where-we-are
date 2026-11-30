#ifndef HOST_WORLD_ROOMS_VIEW_H
#define HOST_WORLD_ROOMS_VIEW_H

#include "simcore.h"
#include "view.h"
#include "world_view.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* Ab diesem Zoom liegt das Dach als solide Fernansicht über dem Grundriss. */
#define HOST_ROOF_ZOOM 0.55f
#define HOST_ROOF_RECTS 16

typedef struct {
    bool gable;
    bool horizontal;
    int32_t depth;
    int32_t ridge;
} host_roof_plan_t;

typedef struct {
    int32_t x;
    int32_t y;
    int32_t w;
    int32_t h;
    int32_t color[3];
} host_roof_rect_t;

typedef struct {
    host_roof_rect_t first[HOST_ROOF_RECTS];
    int first_count;
    host_roof_rect_t eave[HOST_ROOF_RECTS];
    int eave_count;
} host_roof_evidence_t;

/* First/Traufe aus Kern-Raum-Views ableiten; keine Raumregel im Host. */
bool host_world_rooms_roof_plan(const simcore_room_view_t *room,
                                host_roof_plan_t *out);

/* Böden, Wände und Türen aus Kern-Raum-Views. Keine Raumregel im Host. */
void host_world_rooms_draw(host_world_view_t *view, simcore_world_t *world);
/* Dächer als Überlagerung im weiten Blick; im nahen Blick bleibt der Grundriss. */
void host_world_rooms_draw_roofs(host_world_view_t *view,
                                 simcore_world_t *world);
uint32_t host_world_rooms_pick(const simcore_world_t *world,
                               int32_t col, int32_t row);
/* Liegt auf dem Feld ein Raum mit Dach? Nutzt die Kern-Belegung und Raum-Views. */
bool host_world_rooms_roof_at(const simcore_world_t *world,
                              int32_t col, int32_t row);

/* Belegflaechen fuer First und Traufe im 480x270-Dachbild. */
bool host_world_rooms_roof_evidence(const simcore_world_t *world,
                                    const host_camera_t *camera,
                                    host_layout_t layout,
                                    host_roof_evidence_t *out);
void host_roof_evidence_write(FILE *file,
                              const host_roof_evidence_t *evidence);

#endif /* HOST_WORLD_ROOMS_VIEW_H */
