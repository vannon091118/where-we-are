/* M3.3: der ausgewiesene Bauplatz in der Weltkarte. */
#include "ui_build.h"
#include "ui_shared.h"

void host_ui_draw_build_spot(const simcore_world_t *world,
                             const host_selection_t *selection) {
    if (!host_build_spot_present(world)) return;
    Rectangle r = { 108, 185, 88, 20 };
    bool selected = selection->kind == HOST_SELECT_BUILD
        && selection->id == HOST_BUILD_SPOT_ID;
    host_ui_object_card("world.build.1", r, "build", HOST_BUILD_SPOT_ID,
                        selected);
    label("world.build.1.name", "BAUPLATZ", r.x + 3, r.y,
          r.width - 6, 8, C_TEXT);
    if (selected) {
        host_ui_cause_label("world.build.1.cause", "Bauen wählen", r);
    } else {
        label("world.build.1.pos", "Feld 7,0", r.x + 3,
              r.y + 11, r.width - 6, 8, C_MUTED);
    }
}