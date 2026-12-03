/* M5-Belege: dieselbe Live-Zeichnung bei 480x270, 960x540 und 1920x1080. */
#include "m5_capture.h"
#include "evidence_time.h"
#include "live_panels.h"
#include "view.h"

static bool export_exact(const char *path, int width, int height) {
    Image screen = LoadImageFromScreen();
    if (!screen.data) return false;
    /* Windows-DPI: der Framebuffer ist groesser als das logische Fenster.
       Raylib legt den Canvas 1:1 links unten ab; exakt zuschneiden. */
    if (screen.width < width || screen.height < height) {
        ImageResize(&screen, width, height);
    } else if (screen.width != width || screen.height != height) {
        float offset_y = (float)(screen.height - height);
        ImageCrop(&screen, (Rectangle){ 0, offset_y, (float)width,
                                        (float)height });
    }
    bool ok = ExportImage(screen, path);
    UnloadImage(screen);
    return ok;
}

bool host_m5_capture(host_world_view_t *view, simcore_world_t *world,
                     const host_live_actions_t *state,
                     int width, int height, float zoom,
                     float center_x, float center_y, const char *path) {
    if (!view || !world || !path || width < 240 || height < 240) return false;
    SetWindowSize(width, height);
    host_layout_t layout = host_layout_for(width, height);
    host_camera_set(&view->camera, center_x, center_y, zoom);
    for (int frame = 0; frame < 3; ++frame) {
        /* Belegbilder brauchen den festen Takt, nicht die Wanduhr. */
        host_world_view_draw(view, world, HOST_EVIDENCE_SECONDS);
        BeginTextureMode(view->target);
        if (state) {
            host_live_actions_draw(view, world, state);
            host_live_panels_draw(view, world, state);
        }
        EndTextureMode();
        BeginDrawing();
        ClearBackground((Color){ 8, 10, 13, 255 });
        host_world_view_present(view, layout);
        EndDrawing();
    }
    return export_exact(path, width, height);
}

bool host_m5_sample(Vector2 screen_point, Color *out_color) {
    if (!out_color) return false;
    Image image = LoadImageFromScreen();
    if (!image.data) return false;
    int offset_y = image.height - GetScreenHeight();
    int x = (int)screen_point.x;
    int y = (int)screen_point.y + offset_y;
    bool inside = x >= 0 && y >= 0 && x < image.width && y < image.height;
    if (inside) *out_color = GetImageColor(image, x, y);
    UnloadImage(image);
    return inside;
}
