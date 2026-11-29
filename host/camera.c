#include "camera.h"

void host_camera_set(host_camera_t *camera, float center_x, float center_y,
                     float zoom) {
    if (!camera) return;
    camera->center_x = center_x;
    camera->center_y = center_y;
    camera->zoom = zoom > 0.0f ? zoom : HOST_CAMERA_100;
}

float host_camera_vpx_per_world(const host_camera_t *camera) {
    if (!camera) return 0.5f;
    return 0.5f * camera->zoom;
}

Vector2 host_camera_world_to_view(const host_camera_t *camera,
                                  float world_x, float world_y) {
    float scale = host_camera_vpx_per_world(camera);
    return (Vector2){
        (float)HOST_VIEW_W * 0.5f + (world_x - camera->center_x) * scale,
        (float)HOST_VIEW_H * 0.5f + (world_y - camera->center_y) * scale,
    };
}

Vector2 host_camera_view_to_world(const host_camera_t *camera,
                                  Vector2 view) {
    float scale = host_camera_vpx_per_world(camera);
    if (scale <= 0.0f) return (Vector2){ 0, 0 };
    return (Vector2){
        camera->center_x + (view.x - (float)HOST_VIEW_W * 0.5f) / scale,
        camera->center_y + (view.y - (float)HOST_VIEW_H * 0.5f) / scale,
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

    /* Der Ankerpunkt liegt vor und nach dem Zoom an derselben Stelle im
       virtuellen Puffer: Abstand in Pixeln bleibt, Weltabstand schrumpft
       mit dem Verhaeltnis der Massstaebe. */
    float old_scale = host_camera_vpx_per_world(camera);
    float offset_x = anchor_world_x - camera->center_x;
    float offset_y = anchor_world_y - camera->center_y;
    camera->zoom = new_zoom;
    float new_scale = host_camera_vpx_per_world(camera);
    float ratio = old_scale / new_scale;
    camera->center_x = anchor_world_x - offset_x * ratio;
    camera->center_y = anchor_world_y - offset_y * ratio;
}

void host_camera_pan(host_camera_t *camera, float dx, float dy) {
    if (!camera) return;
    camera->center_x += dx;
    camera->center_y += dy;
}
