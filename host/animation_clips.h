#ifndef HOST_ANIMATION_CLIPS_H_INCLUDED
#define HOST_ANIMATION_CLIPS_H_INCLUDED

#include <stdbool.h>

#define HOST_CLIP_MAX 64
#define HOST_CLIP_FRAMES 16
#define HOST_CLIP_ID 40

/* Laufzeitform eines Clips. Die Werte kommen aus content/animations/ und
   werden von scripts/gen_host_content.py in HOST_CLIPS gebacken. */
typedef struct {
    char id[HOST_CLIP_ID];
    char action[HOST_CLIP_ID];
    char direction[HOST_CLIP_ID];
    char asset[HOST_CLIP_ID];
    int frame_count;
    int frame_indices[HOST_CLIP_FRAMES];
    int durations_ms[HOST_CLIP_FRAMES];
    int anchor_x;
    int anchor_y;
    bool loop;
    int equipment_count;
    const char *equipment[8];
} host_clip_t;

typedef struct {
    int count;
    host_clip_t items[HOST_CLIP_MAX];
} host_clips_t;

#endif /* HOST_ANIMATION_CLIPS_H_INCLUDED */
