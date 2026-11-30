#ifndef HOST_SAVE_MENU_H
#define HOST_SAVE_MENU_H

#include "simcore.h"

#include <stdbool.h>

typedef struct host_save_menu {
    bool open;
    int slot;
    char notice[96];
    bool notice_ok;
} host_save_menu_t;

typedef enum host_save_menu_action {
    HOST_SAVE_MENU_SAVE = 1,
    HOST_SAVE_MENU_LOAD = 2
} host_save_menu_action_t;

void host_save_menu_init(host_save_menu_t *menu);
bool host_save_menu_key(host_save_menu_t *menu, simcore_world_t *world,
                        int *ticks_done);
bool host_save_menu_action(host_save_menu_t *menu, simcore_world_t *world,
                           int *ticks_done, host_save_menu_action_t action);
void host_save_menu_draw(const host_save_menu_t *menu);

#endif /* HOST_SAVE_MENU_H */
