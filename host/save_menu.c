/* Save-Menue: reine Anzeige und Eingabe. Jeder Schreib- und Ladevorgang
   laeuft ueber den Desktop-SaveStore; der Kern bleibt die einzige Quelle. */
#include "save_menu.h"
#include "host_input.h"
#include "save_store.h"
#include "ui_shared.h"

#include <limits.h>
#include <stdio.h>

static void sync_ticks(simcore_world_t *world, int *ticks_done) {
    int64_t tick = 0;
    if (!ticks_done || simcore_get_tick(world, &tick) != SIMCORE_OK) return;
    if (tick < 0) tick = 0;
    *ticks_done = tick > INT_MAX ? INT_MAX : (int)tick;
}

void host_save_menu_init(host_save_menu_t *menu) {
    if (!menu) return;
    menu->open = false;
    menu->slot = 1;
    menu->notice[0] = '\0';
    menu->notice_ok = false;
}

bool host_save_menu_action(host_save_menu_t *menu, simcore_world_t *world,
                           int *ticks_done, host_save_menu_action_t action) {
    if (!menu || !world) return false;
    bool ok;
    if (action == HOST_SAVE_MENU_SAVE) {
        ok = host_save_store_save(world, menu->slot, menu->notice,
                                  sizeof(menu->notice));
    } else if (action == HOST_SAVE_MENU_LOAD) {
        ok = host_save_store_load(world, menu->slot, menu->notice,
                                  sizeof(menu->notice));
        if (ok) sync_ticks(world, ticks_done);
    } else {
        snprintf(menu->notice, sizeof(menu->notice), "Unbekannte Aktion");
        ok = false;
    }
    menu->notice_ok = ok;
    return ok;
}

bool host_save_menu_key(host_save_menu_t *menu, simcore_world_t *world,
                        int *ticks_done) {
    if (!menu) return false;
    if (host_input_key(KEY_F5)) {
        menu->open = !menu->open;
        menu->notice_ok = false;
        snprintf(menu->notice, sizeof(menu->notice),
                 menu->open ? "Slot 1-3 waehlen" : "Menue geschlossen");
        return true;
    }
    if (!menu->open) return false;
    if (host_input_key(KEY_ESCAPE)) {
        menu->open = false;
        return true;
    }
    if (host_input_key(KEY_ONE)) menu->slot = 1;
    if (host_input_key(KEY_TWO)) menu->slot = 2;
    if (host_input_key(KEY_THREE)) menu->slot = 3;
    if (host_input_key(KEY_S)) {
        host_save_menu_action(menu, world, ticks_done, HOST_SAVE_MENU_SAVE);
    }
    if (host_input_key(KEY_L)) {
        host_save_menu_action(menu, world, ticks_done, HOST_SAVE_MENU_LOAD);
    }
    return true;
}

void host_save_menu_draw(const host_save_menu_t *menu) {
    if (!menu) return;
    panel("save.menu", (Rectangle){ 140.0f, 72.0f, 200.0f, 130.0f });
    label("save.title", "SPEICHERN / LADEN", 150.0f, 80.0f, 180.0f, 10,
          C_GOLD);
    for (int slot = 1; slot <= HOST_SAVE_SLOTS; ++slot) {
        char text[32];
        snprintf(text, sizeof(text), "Slot %d%s", slot,
                 host_save_store_exists(slot) ? " *" : "");
        label(slot == 1 ? "save.slot.1"
                        : (slot == 2 ? "save.slot.2" : "save.slot.3"),
              text, 152.0f, (float)(94 + (slot - 1) * 14), 180.0f, 10,
              slot == menu->slot ? C_GOLD : C_TEXT);
    }
    label("save.hint.1", "1-3 Slot   S Speichern", 150.0f, 143.0f, 180.0f,
          9, C_MUTED);
    label("save.hint.2", "L Laden    Esc Schliessen", 150.0f, 155.0f, 180.0f,
          9, C_MUTED);
    label("save.notice", menu->notice, 150.0f, 175.0f, 180.0f, 9,
          menu->notice_ok ? C_GOLD : C_MUTED);
}
