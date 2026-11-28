/* Ereignisbereich: die jüngsten Ereignisse kommen aus simcore_get_event. */
#include "raylib.h"
#include "simcore.h"
#include "view.h"

#include <stdint.h>

static const char *event_kind_text(int kind) {
    switch (kind) {
    case SIMCORE_EVENT_WEATHER: return "Wetter";
    case SIMCORE_EVENT_GROWTH: return "Wachstum";
    case SIMCORE_EVENT_RAID: return "Ueberfall";
    case SIMCORE_EVENT_HAVEN: return "Zuflucht";
    default: return "Ereignis";
    }
}

void host_draw_events(const simcore_world_t *world) {
    DrawRectangle(8, 190, 464, 30, (Color){ 26, 33, 44, 255 });
    DrawRectangleLinesEx((Rectangle){ 8, 190, 464, 30 }, 1,
                         (Color){ 72, 96, 116, 255 });
    uint32_t count = 0;
    simcore_get_event_count(world, &count);
    DrawText(TextFormat("EREIGNISSE (Kern: %u)", count), 12, 192, 6,
             (Color){ 150, 170, 184, 255 });
    if (count == 0) {
        DrawText("keine Ereignisse", 12, 202, 6,
                 (Color){ 170, 184, 188, 255 });
        return;
    }
    for (uint32_t i = 0; i < count && i < 2; ++i) {
        simcore_event_view_t event = { 0 };
        if (simcore_get_event(world, i, &event) != SIMCORE_OK) continue;
        DrawText(TextFormat("E%u %s  Region %d  T%lld", i + 1,
                            event_kind_text(event.kind), event.region,
                            (long long)event.tick),
                 12, 201 + (int)i * 9, 6,
                 i == 0 ? (Color){ 230, 206, 150, 255 }
                        : (Color){ 170, 184, 188, 255 });
    }
}
