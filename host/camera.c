#include "camera.h"

#include <math.h>

void host_camera_set(host_camera_t *camera, float center_x, float center_y,
                     float zoom) {
    if (!camera) return;
    camera->center_x = center_x;
    camera->center_y = center_y;
    camera->zoom = zoom > 0.0f ? zoom : HOST_CAMERA_100;
    host_camera_clamp(camera);
}

float host_camera_vpx_per_world(const host_camera_t *camera) {
    if (!camera) return 0.5f;
    return 0.5f * camera->zoom;
}

void host_camera_clamp(host_camera_t *camera) {
    if (!camera) return;
    camera->center_x = host_field_wrap_x(camera->center_x);
    /* y endet am Pol: dieselbe Klemme wie im Sampler, keine zweite Regel. */
    camera->center_y = host_field_clamp_y(camera->center_y);
    float scale = host_camera_vpx_per_world(camera);
    if (scale <= 0.0f) return;
    float half_h = (float)HOST_VIEW_H * 0.5f / scale;
    if (half_h * 2.0f >= HOST_WORLD_HEIGHT) {
        camera->center_y = HOST_WORLD_HEIGHT * 0.5f;
        return;
    }
    if (camera->center_y < half_h) camera->center_y = half_h;
    if (camera->center_y > HOST_WORLD_HEIGHT - half_h) {
        camera->center_y = HOST_WORLD_HEIGHT - half_h;
    }
}

Vector2 host_camera_world_to_view(const host_camera_t *camera,
                                  float world_x, float world_y) {
    float scale = host_camera_vpx_per_world(camera);
    float squeeze = host_map_squeeze(world_y);
    float dx = host_field_wrap_delta(world_x - camera->center_x);
    return (Vector2){
        (float)HOST_VIEW_W * 0.5f + dx * squeeze * scale,
        (float)HOST_VIEW_H * 0.5f + (world_y - camera->center_y) * scale,
    };
}

Vector2 host_camera_view_to_world(const host_camera_t *camera,
                                  Vector2 view) {
    float scale = host_camera_vpx_per_world(camera);
    if (scale <= 0.0f) return (Vector2){ 0, 0 };
    float world_y = camera->center_y
        + (view.y - (float)HOST_VIEW_H * 0.5f) / scale;
    float squeeze = host_map_squeeze(world_y);
    if (squeeze < 0.02f) squeeze = 0.02f;
    float dx = (view.x - (float)HOST_VIEW_W * 0.5f) / (scale * squeeze);
    return (Vector2){
        host_field_wrap_x(camera->center_x + dx),
        world_y,
    };
}

Rectangle host_camera_world_bounds(const host_camera_t *camera) {
    float scale = host_camera_vpx_per_world(camera);
    float half_w = (float)HOST_VIEW_W * 0.5f / scale;
    float half_h = (float)HOST_VIEW_H * 0.5f / scale;
    return (Rectangle){
        camera->center_x - half_w,
        camera->center_y - half_h,
        half_w * 2.0f,
        half_h * 2.0f,
    };
}

void host_camera_zoom(host_camera_t *camera, float delta,
                      float anchor_world_x, float anchor_world_y) {
    if (!camera) return;
    float old_zoom = camera->zoom > 0.0f ? camera->zoom : HOST_CAMERA_100;
    float new_zoom = old_zoom + delta;
    if (new_zoom < HOST_CAMERA_20) new_zoom = HOST_CAMERA_20;
    if (new_zoom > HOST_CAMERA_450) new_zoom = HOST_CAMERA_450;
    if (new_zoom == old_zoom) return;

    /* Der Ankerpunkt bleibt an derselben Stelle im virtuellen Puffer. Mit der
       Breitengrad-Stauchung ist das kein reiner Massstabsverhaeltnis mehr;
       deshalb wird der Anker vor und nach dem Zoom gerechnet. */
    Vector2 screen = host_camera_world_to_view(camera, anchor_world_x,
                                               anchor_world_y);
    camera->zoom = new_zoom;
    float scale = host_camera_vpx_per_world(camera);
    float squeeze = host_map_squeeze(anchor_world_y);
    if (squeeze < 0.02f) squeeze = 0.02f;
    float dx = (screen.x - (float)HOST_VIEW_W * 0.5f) / (scale * squeeze);
    camera->center_x = host_field_wrap_x(anchor_world_x - dx);
    camera->center_y = anchor_world_y
        - (screen.y - (float)HOST_VIEW_H * 0.5f) / scale;
    host_camera_clamp(camera);
}

void host_camera_pan(host_camera_t *camera, float dx, float dy) {
    if (!camera) return;
    camera->center_x = host_field_wrap_x(camera->center_x + dx);
    camera->center_y += dy;
    host_camera_clamp(camera);
}
