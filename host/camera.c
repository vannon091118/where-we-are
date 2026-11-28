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
