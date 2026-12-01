/* Tastencheck: prueft die Bindungen des Live-Hosts ohne Fenster. Die
   Handler lesen ueber host_input; hier wird der Zustand gesetzt, den sonst
   Raylib liefert. Kein Pixel, kein Renderer, nur Bindung und Wirkung. */
#include "ux_keys.h"
#include "camera.h"
#include "host_input.h"
#include "live_actions.h"
#include "live_panels.h"
#include "save_menu.h"
#include "save_store.h"
#include "selection.h"
#include "view.h"
#include "world.h"
#include "world_view.h"

#include <stdbool.h>
#include <stdio.h>

#define UX_KEYS_JSON "docs/09-planning/bilder/ux-keys.json"

static int fehler = 0;
static int geprueft = 0;

static void check(const char *name, bool ok) {
    ++geprueft;
    printf("%s %s\n", ok ? "OK" : "BLOCK", name);
    if (!ok) ++fehler;
}

static void panels(simcore_world_t *world, host_live_actions_t *actions) {
    host_input_set_key(KEY_E);
    bool handled = host_live_panels_key(actions, world);
    check("E oeffnet Events", handled && actions->panel == 1);
    host_input_set_key(KEY_E);
    handled = host_live_panels_key(actions, world);
    check("E schliesst Events", handled && actions->panel == 0);
    host_input_set_key(KEY_R);
    handled = host_live_panels_key(actions, world);
    check("R oeffnet Rezepte", handled && actions->panel == 2);
    int32_t start = actions->recipe_index;
    host_input_set_key(KEY_DOWN);
    host_live_panels_key(actions, world);
    check("Pfeil runter waehlt Rezept", actions->recipe_index != start);
    host_input_set_key(KEY_UP);
    host_live_panels_key(actions, world);
    check("Pfeil hoch waehlt zurueck", actions->recipe_index == start);
    actions->selection.kind = HOST_SELECT_CITIZEN;
    actions->selection.id = 2;
    uint32_t recipes = 0;
    bool assigned = false;
    simcore_get_recipe_count(world, &recipes);
    for (uint32_t i = 0; i < recipes && !assigned; ++i) {
        actions->recipe_index = (int32_t)i;
        actions->last_status = -1;
        host_input_set_key(KEY_ENTER);
        host_live_panels_key(actions, world);
        assigned = actions->last_status == SIMCORE_OK;
    }
    check("Enter aktiviert Rezept", assigned);
    host_input_set_key(KEY_ESCAPE);
    host_live_panels_key(actions, world);
    check("ESC schliesst Panel", actions->panel == 0);
}

static void menu(simcore_world_t *world) {
    host_save_store_set_dir("build/ux-keys");
    host_save_menu_t save;
    host_save_menu_init(&save);
    int ticks = 0;
    host_input_set_key(KEY_F5);
    bool handled = host_save_menu_key(&save, world, &ticks);
    check("F5 oeffnet Menue", handled && save.open);
    host_input_set_key(KEY_TWO);
    host_save_menu_key(&save, world, &ticks);
    check("2 waehlt Slot 2", save.slot == 2);
    host_input_set_key(KEY_ONE);
    host_save_menu_key(&save, world, &ticks);
    check("1 waehlt Slot 1", save.slot == 1);
    host_input_set_key(KEY_THREE);
    host_save_menu_key(&save, world, &ticks);
    check("3 waehlt Slot 3", save.slot == 3);
    host_input_set_key(KEY_S);
    host_save_menu_key(&save, world, &ticks);
    check("S speichert", save.notice[0] != '\0' && save.notice_ok);
    save.notice[0] = '\0';
    save.notice_ok = false;
    host_input_set_key(KEY_L);
    host_save_menu_key(&save, world, &ticks);
    check("L laedt", save.notice[0] != '\0' && save.notice_ok);
    host_input_set_key(KEY_ESCAPE);
    host_save_menu_key(&save, world, &ticks);
    check("ESC schliesst Menue", !save.open);
}

static void camera(host_world_view_t *view, host_layout_t layout) {
    host_camera_set(&view->camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    host_input_set_mouse((Vector2){ 640.0f, 360.0f });
    host_input_set_wheel(1.0f);
    host_world_view_input(view, layout);
    check("Mausrad zoomt", view->camera.zoom != HOST_CAMERA_100);
    host_input_reset();
    host_input_set_down(KEY_D);
    host_input_set_frame_time(0.5f);
    float x0 = view->camera.center_x;
    host_world_view_input(view, layout);
    check("D pannt nach rechts", view->camera.center_x > x0);
    host_input_reset();
    host_input_set_down(KEY_S);
    host_input_set_frame_time(0.5f);
    float y0 = view->camera.center_y;
    host_world_view_input(view, layout);
    check("S pannt nach unten", view->camera.center_y > y0);
    host_input_reset();
    host_input_set_down(KEY_A);
    host_input_set_frame_time(0.5f);
    float xa = view->camera.center_x;
    host_world_view_input(view, layout);
    check("A pannt nach links", view->camera.center_x < xa);
    host_input_reset();
    host_input_set_down(KEY_W);
    host_input_set_frame_time(0.5f);
    float yw = view->camera.center_y;
    host_world_view_input(view, layout);
    check("W pannt nach oben", view->camera.center_y < yw);
    host_input_reset();
    host_input_set_down(KEY_LEFT);
    host_input_set_frame_time(0.5f);
    float xl = view->camera.center_x;
    host_world_view_input(view, layout);
    check("Pfeil links pannt", view->camera.center_x < xl);
    host_input_reset();
    host_input_set_down(KEY_RIGHT);
    host_input_set_frame_time(0.5f);
    float xr = view->camera.center_x;
    host_world_view_input(view, layout);
    check("Pfeil rechts pannt", view->camera.center_x > xr);
}

int host_run_ux_keys(void) {
    simcore_world_t *world = host_build_world();
    if (!world) {
        fprintf(stderr, "BLOCK: Welt\n");
        return 1;
    }
    host_input_reset();
    host_live_actions_t actions;
    host_live_actions_init(&actions);
    panels(world, &actions);
    menu(world);
    host_world_view_t view = { 0 };
    camera(&view, host_layout_for(1280, 720));

    FILE *file = fopen(UX_KEYS_JSON, "wb");
    if (file) {
        fprintf(file, "{\n  \"slice\": \"UX-Keys\",\n  \"checks\": %d,\n"
                "  \"fehler\": %d,\n  \"zoom\": %.2f,\n"
                "  \"center\": [%.1f, %.1f]\n}\n",
                geprueft, fehler, view.camera.zoom,
                view.camera.center_x, view.camera.center_y);
        fclose(file);
    }
    simcore_destroy(world);
    if (fehler) {
        fprintf(stderr, "BLOCK: UX-Keys %d von %d Bindungen\n", fehler, geprueft);
        return 1;
    }
    printf("UX-KEYS PASS %d Bindungen, Zoom %.2f, Pan %.1f/%.1f\n",
           geprueft, view.camera.zoom, view.camera.center_x,
           view.camera.center_y);
    return 0;
}
