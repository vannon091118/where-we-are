#include "assets.h"
#include "generated_content.h"

#include <stdio.h>
#include <string.h>

#define ASSET_MAGIC "WWAT"
#define ASSET_VERSION 1u
#define ASSET_RECORD_SIZE 160

static bool read_exact(FILE *file, void *data, size_t size) {
    return fread(data, 1, size, file) == size;
}

bool host_assets_load(host_assets_t *assets, const char *index_path, const char *texture_path) {
    if (!assets || !index_path || !texture_path) return false;
    memset(assets, 0, sizeof(*assets));
    FILE *file = fopen(index_path, "rb");
    if (!file) {
        fprintf(stderr, "BLOCK: Atlasindex fehlt: %s\n", index_path);
        return false;
    }
    char magic[4];
    uint32_t version = 0;
    uint32_t count = 0;
    bool ok = read_exact(file, magic, sizeof(magic))
        && read_exact(file, &version, sizeof(version))
        && read_exact(file, &count, sizeof(count));
    if (!ok || memcmp(magic, ASSET_MAGIC, sizeof(magic)) != 0
        || version != ASSET_VERSION || count == 0 || count > HOST_ASSET_MAX) {
        fprintf(stderr, "BLOCK: Atlasindex ungueltig: %s\n", index_path);
        fclose(file);
        return false;
    }
    for (uint32_t index = 0; index < count; ++index) {
        unsigned char record[ASSET_RECORD_SIZE];
        if (!read_exact(file, record, sizeof(record))) {
            fprintf(stderr, "BLOCK: Atlasindex abgeschnitten\n");
            fclose(file);
            return false;
        }
        const char *id = (const char *)record;
        size_t id_len = 0;
        while (id_len < HOST_ASSET_ID - 1 && id[id_len] != '\0') ++id_len;
        memcpy(assets->items[index].id, id, id_len);
        assets->items[index].id[id_len] = '\0';
        const int32_t *fields = (const int32_t *)(record + HOST_ASSET_ID);
        host_asset_t *item = &assets->items[index];
        item->x = fields[0];
        item->y = fields[1];
        item->w = fields[2];
        item->h = fields[3];
        item->frame_w = fields[4];
        item->frame_h = fields[5];
        item->frame_count = fields[6];
        item->anchor_x = fields[7];
        item->anchor_y = fields[8];
        memcpy(item->durations, fields + 9, sizeof(item->durations));
        if (!item->id[0] || item->frame_count < 1 || item->frame_count > HOST_ASSET_FRAMES
            || item->frame_w <= 0 || item->frame_h <= 0) {
            fprintf(stderr, "BLOCK: Atlasdatensatz %u ungueltig\n", index);
            fclose(file);
            return false;
        }
    }
    fclose(file);
    assets->texture = LoadTexture(texture_path);
    if (assets->texture.id == 0) {
        fprintf(stderr, "BLOCK: Atlastextur fehlt: %s\n", texture_path);
        return false;
    }
    SetTextureFilter(assets->texture, TEXTURE_FILTER_POINT);
    assets->count = (int)count;
    return true;
}

void host_assets_unload(host_assets_t *assets) {
    if (!assets) return;
    if (assets->texture.id != 0) UnloadTexture(assets->texture);
    memset(assets, 0, sizeof(*assets));
}

const host_asset_t *host_asset_find(const host_assets_t *assets, const char *id) {
    if (!assets || !id) return NULL;
    for (int index = 0; index < assets->count; ++index) {
        if (strcmp(assets->items[index].id, id) == 0) return &assets->items[index];
    }
    return NULL;
}

int host_asset_frame(const host_asset_t *asset, float elapsed_seconds) {
    if (!asset || asset->frame_count <= 1) return 0;
    int64_t total = 0;
    for (int index = 0; index < asset->frame_count; ++index) {
        total += asset->durations[index];
    }
    if (total <= 0) return 0;
    int64_t elapsed_ms = (int64_t)(elapsed_seconds * 1000.0f);
    if (elapsed_ms < 0) elapsed_ms = 0;
    int64_t rest = elapsed_ms % total;
    for (int index = 0; index < asset->frame_count; ++index) {
        if (rest < asset->durations[index]) return index;
        rest -= asset->durations[index];
    }
    return 0;
}

void host_asset_draw(const host_assets_t *assets, const host_asset_t *asset,
                     int frame, float x, float y, int scale, Color tint) {
    if (!assets || !asset || scale <= 0) return;
    if (frame < 0 || frame >= asset->frame_count) frame = 0;
    Rectangle source = {
        (float)(asset->x + frame * asset->frame_w),
        (float)asset->y,
        (float)asset->frame_w,
        (float)asset->frame_h,
    };
    Rectangle dest = {
        x,
        y,
        (float)(asset->frame_w * scale),
        (float)(asset->frame_h * scale),
    };
    DrawTexturePro(assets->texture, source, dest, (Vector2){0.0f, 0.0f}, 0.0f, tint);
}

void host_asset_draw_f_scaled(const host_assets_t *assets, const host_asset_t *asset,
                              int frame, float x, float y, float scale_x,
                              float scale_y, Color tint) {
    if (!assets || !asset || scale_x <= 0.0f || scale_y <= 0.0f) return;
    if (frame < 0 || frame >= asset->frame_count) frame = 0;
    Rectangle source = {
        (float)(asset->x + frame * asset->frame_w),
        (float)asset->y,
        (float)asset->frame_w,
        (float)asset->frame_h,
    };
    Rectangle dest = {
        x,
        y,
        (float)asset->frame_w * scale_x,
        (float)asset->frame_h * scale_y,
    };
    DrawTexturePro(assets->texture, source, dest, (Vector2){0.0f, 0.0f}, 0.0f, tint);
}

void host_asset_draw_f(const host_assets_t *assets, const host_asset_t *asset,
                       int frame, float x, float y, float scale, Color tint) {
    host_asset_draw_f_scaled(assets, asset, frame, x, y, scale, scale, tint);
}

void host_asset_draw_foot(const host_assets_t *assets, const host_asset_t *asset,
                          int frame, float foot_x, float foot_y, int scale, Color tint) {
    if (!asset) return;
    host_asset_draw(assets, asset, frame,
                    foot_x - (float)(asset->anchor_x * scale),
                    foot_y - (float)(asset->anchor_y * scale),
                    scale, tint);
}

void host_asset_draw_foot_f(const host_assets_t *assets, const host_asset_t *asset,
                            int frame, float foot_x, float foot_y, float scale,
                            Color tint) {
    if (!asset) return;
    host_asset_draw_f(assets, asset, frame,
                      foot_x - (float)asset->anchor_x * scale,
                      foot_y - (float)asset->anchor_y * scale,
                      scale, tint);
}

void host_asset_draw_shadow(const host_assets_t *assets, const host_asset_t *asset,
                            int frame, float foot_x, float foot_y, int scale) {
    if (!asset) return;
    Color shadow = {0, 0, 0, 90};
    host_asset_draw_foot(assets, asset, frame,
                         foot_x + (float)(scale * 3) / 2.0f,
                         foot_y + (float)scale, scale, shadow);
}

void host_asset_draw_shadow_f(const host_assets_t *assets, const host_asset_t *asset,
                              int frame, float foot_x, float foot_y, float scale) {
    if (!asset) return;
    Color shadow = {0, 0, 0, 90};
    host_asset_draw_foot_f(assets, asset, frame,
                           foot_x + scale * 1.5f,
                           foot_y + scale, scale, shadow);
}

void host_clips_from_content(host_clips_t *clips) {
    if (!clips) return;
    memset(clips, 0, sizeof(*clips));
    for (size_t i = 0; i < HOST_CLIP_COUNT && clips->count < HOST_CLIP_MAX; ++i) {
        const host_clip_def_t *source = &HOST_CLIPS[i];
        host_clip_t *clip = &clips->items[clips->count++];
        snprintf(clip->id, sizeof(clip->id), "%s", source->id);
        snprintf(clip->action, sizeof(clip->action), "%s", source->action);
        snprintf(clip->direction, sizeof(clip->direction), "%s", source->direction);
        snprintf(clip->asset, sizeof(clip->asset), "%s", source->asset);
        clip->frame_count = source->frame_count;
        for (int frame = 0; frame < source->frame_count && frame < HOST_CLIP_FRAMES; ++frame) {
            clip->frame_indices[frame] = source->frame_indices[frame];
            clip->durations_ms[frame] = source->durations_ms[frame];
        }
        clip->anchor_x = source->anchor_x;
        clip->anchor_y = source->anchor_y;
        clip->loop = source->loop;
        clip->equipment_count = source->equipment_count;
        for (int item = 0; item < source->equipment_count && item < 8; ++item) {
            clip->equipment[item] = source->equipment[item];
        }
    }
}

const host_clip_t *host_clip_find(const host_clips_t *clips, const char *action,
                                  const char *direction) {
    if (!clips || !action) return NULL;
    for (int i = 0; i < clips->count; ++i) {
        const host_clip_t *clip = &clips->items[i];
        if (strcmp(clip->action, action) != 0) continue;
        if (!direction || strcmp(clip->direction, direction) == 0) return clip;
    }
    for (int i = 0; i < clips->count; ++i) {
        if (strcmp(clips->items[i].action, action) == 0) return &clips->items[i];
    }
    return NULL;
}

static int clip_duration(const host_clip_t *clip, int frame) {
    int value = clip->durations_ms[frame];
    return value > 0 ? value : 1;
}

int host_clip_frame(const host_clip_t *clip, float elapsed_seconds) {
    if (!clip || clip->frame_count <= 0) return 0;
    int total = 0;
    for (int i = 0; i < clip->frame_count; ++i) total += clip_duration(clip, i);
    int remaining = (int)(elapsed_seconds * 1000.0f);
    if (!clip->loop && remaining >= total) remaining = total - 1;
    remaining %= total;
    int frame = 0;
    while (frame < clip->frame_count - 1 && remaining >= clip_duration(clip, frame)) {
        remaining -= clip_duration(clip, frame);
        ++frame;
    }
    return clip->frame_indices[frame];
}
