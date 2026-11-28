/* Hash, Renderpfad und PNG-Ausgabe. Keine fachliche Regel. */
#include "session.h"
#include "hash.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>

static void hash_hex(const uint8_t hash[32], char out[65]) {
    for (int i = 0; i < 32; ++i) snprintf(out + i * 2, 3, "%02x", hash[i]);
    out[64] = 0;
}

bool host_hash_now(simcore_world_t *world, char out[65]) {
    uint8_t raw[32];
    if (simcore_get_hash(world, raw) != SIMCORE_OK) return false;
    hash_hex(raw, out);
    return true;
}

bool host_advance_ticks(simcore_world_t *world, int *ticks_done, int count) {
    for (int i = 0; i < count; ++i) {
        if (simcore_tick(world, 1) != SIMCORE_OK) return false;
        (*ticks_done)++;
    }
    return true;
}

bool host_select_citizen(simcore_world_t *world, uint32_t citizen) {
    simcore_command_t_payload select = { SIMCORE_CMD_SELECT, citizen, 0, 0, 0 };
    return simcore_dispatch(world, &select) == SIMCORE_OK;
}

uint32_t host_selected_citizen(const simcore_world_t *world) {
    uint32_t selected = 0;
    simcore_get_selected_citizen(world, &selected);
    return selected;
}

void host_render_frame_mode(RenderTexture2D target, simcore_world_t *world,
                            int ticks_done,
                            const host_selection_t *selection,
                            const char *start, const char *current,
                            const char *notice, host_layout_t layout,
                            const host_click_trace_t *click,
                            const char *sequence,
                            const struct host_action_state *actions,
                            host_ui_mode_t mode) {
    BeginTextureMode(target);
    host_draw_scene_mode(world, ticks_done, selection, start, current, notice,
                         layout, click, sequence, mode, actions);
    EndTextureMode();
    BeginDrawing();
    host_present(target, layout);
    EndDrawing();
}

void host_render_frame(RenderTexture2D target, simcore_world_t *world,
                       int ticks_done, const host_selection_t *selection,
                       const char *start, const char *current,
                       const char *notice, host_layout_t layout,
                       const host_click_trace_t *click,
                       const char *sequence) {
    host_render_frame_mode(target, world, ticks_done, selection, start,
                           current, notice, layout, click, sequence, NULL,
                           HOST_UI_M3_2);
}

static Image scale_to_layout(Image source, host_layout_t layout) {
    Image out = { 0 };
    out.width = layout.screen_w;
    out.height = layout.screen_h;
    out.mipmaps = 1;
    out.format = PIXELFORMAT_UNCOMPRESSED_R8G8B8A8;
    size_t bytes = (size_t)out.width * (size_t)out.height * 4u;
    out.data = MemAlloc((unsigned int)bytes);
    unsigned char *dst = (unsigned char *)out.data;
    for (size_t i = 0; i < bytes; i += 4) {
        dst[i] = 8; dst[i + 1] = 10; dst[i + 2] = 14; dst[i + 3] = 255;
    }
    const unsigned char *src = (const unsigned char *)source.data;
    for (int y = 0; y < layout.height; ++y) {
        for (int x = 0; x < layout.width; ++x) {
            int sx = x / layout.scale;
            int sy = y / layout.scale;
            if (sx < 0 || sy < 0 || sx >= source.width || sy >= source.height) continue;
            size_t di = ((size_t)(layout.y + y) * (size_t)out.width
                         + (size_t)(layout.x + x)) * 4u;
            size_t si = ((size_t)sy * (size_t)source.width + (size_t)sx) * 4u;
            dst[di] = src[si]; dst[di + 1] = src[si + 1];
            dst[di + 2] = src[si + 2]; dst[di + 3] = src[si + 3];
        }
    }
    int bx = layout.x - 1, by = layout.y - 1;
    int bw = layout.width + 2, bh = layout.height + 2;
    for (int x = bx; x < bx + bw; ++x) {
        for (int y = by; y < by + bh; ++y) {
            if (x < 0 || y < 0 || x >= out.width || y >= out.height) continue;
            if (x != bx && x != bx + bw - 1 && y != by && y != by + bh - 1) continue;
            size_t di = ((size_t)y * (size_t)out.width + (size_t)x) * 4u;
            dst[di] = 58; dst[di + 1] = 72; dst[di + 2] = 86; dst[di + 3] = 255;
        }
    }
    return out;
}

bool host_capture_mode(RenderTexture2D target, simcore_world_t *world,
                       int ticks_done, const host_selection_t *selection,
                       const char *start, const char *current,
                       const char *notice, host_layout_t layout,
                       const host_click_trace_t *click, const char *sequence,
                       const char *path, char pixel_sha[65],
                       const struct host_action_state *actions,
                       host_ui_mode_t mode) {
    for (int frame = 0; frame < 3; ++frame) {
        BeginTextureMode(target);
        host_draw_scene_mode(world, ticks_done, selection, start, current,
                             notice, layout, click, sequence, mode, actions);
        EndTextureMode();
    }
    Image source = LoadImageFromTexture(target.texture);
    if (!source.data) return false;
    ImageFlipVertical(&source);
    ImageFormat(&source, PIXELFORMAT_UNCOMPRESSED_R8G8B8A8);
    Image image = scale_to_layout(source, layout);
    UnloadImage(source);
    if (pixel_sha) {
        uint8_t raw[32];
        size_t bytes = (size_t)image.width * (size_t)image.height * 4u;
        host_sha256((const uint8_t *)image.data, bytes, raw);
        hash_hex(raw, pixel_sha);
    }
    bool ok = ExportImage(image, path);
    UnloadImage(image);
    return ok;
}

bool host_capture(RenderTexture2D target, simcore_world_t *world,
                  int ticks_done, const host_selection_t *selection,
                  const char *start, const char *current, const char *notice,
                  host_layout_t layout, const host_click_trace_t *click,
                  const char *sequence, const char *path,
                  char pixel_sha[65]) {
    return host_capture_mode(target, world, ticks_done, selection, start,
                             current, notice, layout, click, sequence, path,
                             pixel_sha, NULL, HOST_UI_M3_2);
}
