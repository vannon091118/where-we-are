/* Renderpuffer und Praesentation: 480x270, ganzzahlig skaliert. */
#include "raylib.h"
#include "view.h"

#include <stdbool.h>

host_layout_t host_layout_for(int screen_w, int screen_h) {
    host_layout_t layout = { screen_w, screen_h, 1, 0, 0, 0, 0 };
    int scale_x = screen_w / HOST_VIEW_W;
    int scale_y = screen_h / HOST_VIEW_H;
    layout.scale = scale_x < scale_y ? scale_x : scale_y;
    if (layout.scale < 1) layout.scale = 1;
    layout.width = HOST_VIEW_W * layout.scale;
    layout.height = HOST_VIEW_H * layout.scale;
    layout.x = (screen_w - layout.width) / 2;
    layout.y = (screen_h - layout.height) / 2;
    return layout;
}

bool host_screen_to_virtual(Vector2 screen, host_layout_t layout, Vector2 *out) {
    if (!out) return false;
    if (screen.x < (float)layout.x
        || screen.x >= (float)(layout.x + layout.width)
        || screen.y < (float)layout.y
        || screen.y >= (float)(layout.y + layout.height)) {
        return false;
    }
    out->x = (screen.x - (float)layout.x) / (float)layout.scale;
    out->y = (screen.y - (float)layout.y) / (float)layout.scale;
    return true;
}

void host_present(RenderTexture2D target, host_layout_t layout) {
    ClearBackground((Color){ 8, 10, 14, 255 });
    Rectangle source = { 0, 0, (float)HOST_VIEW_W, (float)-HOST_VIEW_H };
    Rectangle dest = {
        (float)layout.x, (float)layout.y,
        (float)layout.width, (float)layout.height
    };
    DrawTexturePro(target.texture, source, dest, (Vector2){ 0, 0 }, 0.0f, WHITE);
    DrawRectangleLines(layout.x - 1, layout.y - 1, layout.width + 2,
                       layout.height + 2, (Color){ 58, 72, 86, 255 });
}

int64_t host_total_amount(const simcore_world_t *world, int32_t resource) {
    int64_t value = 0;
    if (resource >= 0) {
        simcore_get_resource(world, (simcore_resource_t)resource, &value);
    }
    return value;
}

bool host_export_png(const char *path) {
    Image screen = LoadImageFromScreen();
    bool ok = ExportImage(screen, path);
    UnloadImage(screen);
    return ok;
}
