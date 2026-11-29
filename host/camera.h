#ifndef HOST_CAMERA_H_INCLUDED
#define HOST_CAMERA_H_INCLUDED

#include "raylib.h"
#include "view.h"

/* D-76: 100 % zeichnet 2 Weltpunkte je virtuellem Pixel. Die Kamera haelt
   ihren Mittelpunkt in Weltpunkten; sie ist reiner Anzeigezustand und geht
   weder in den Save noch in den Hash. */
typedef struct {
    float center_x;
    float center_y;
    float zoom;
} host_camera_t;

#define HOST_CAMERA_20 0.20f
#define HOST_CAMERA_45 0.45f
#define HOST_CAMERA_60 0.60f
#define HOST_CAMERA_100 1.00f
#define HOST_CAMERA_200 2.00f
#define HOST_CAMERA_450 4.50f

void host_camera_set(host_camera_t *camera, float center_x, float center_y,
                     float zoom);
float host_camera_vpx_per_world(const host_camera_t *camera);
Vector2 host_camera_world_to_view(const host_camera_t *camera,
                                  float world_x, float world_y);
Vector2 host_camera_view_to_world(const host_camera_t *camera,
                                  Vector2 view);
/* Sichtbaren Weltbereich als Rechteck in Weltpunkten. */
Rectangle host_camera_world_bounds(const host_camera_t *camera);

/* Zoom um einen festen Welt-Punkt: der Punkt bleibt auf dem Bildschirm.
   Der Zoom wird auf 20 bis 450 % begrenzt. */
void host_camera_zoom(host_camera_t *camera, float delta,
                      float anchor_world_x, float anchor_world_y);
/* Kamera um den gegebenen Weltpunkt-Offset verschieben. */
void host_camera_pan(host_camera_t *camera, float dx, float dy);

#endif /* HOST_CAMERA_H_INCLUDED */
