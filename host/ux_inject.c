/* Echte Raylib-Eingabe: PlayAutomationEvent schreibt in CORE.Input, host_input
   liest im Fenster ueber IsKeyPressed/IsKeyDown. Kein gesetzter Replay-Zustand,
   also laeuft die Plattform-Event-Schicht mit. Die Typnummern 1/2/7/8 sind die
   internen AutomationEventType-Werte von raylib 5.5. */
#include "ux_inject.h"
#include "camera.h"
#include "host_input.h"
#include "view.h"
#include "world_view.h"

#include <stdbool.h>
#include <stdio.h>

#define UX_INJECT_JSON "docs/09-planning/bilder/ux-inject.json"

static int fehler = 0;
static int geprueft = 0;

static void check(const char *name, bool ok) {
    ++geprueft;
    printf("%s %s\n", ok ? "OK" : "BLOCK", name);
    if (!ok) ++fehler;
}

static void inject(unsigned int type, int a, int b) {
    AutomationEvent event = { 0 };
    event.type = type;
    event.params[0] = a;
    event.params[1] = b;
    PlayAutomationEvent(event);
}

static void frame(void) {
    BeginDrawing();
    ClearBackground(BLACK);
    EndDrawing();
}

int host_run_ux_inject(void) {
    InitWindow(320, 180, "where-we-are ux-inject");
    SetTargetFPS(60);
    host_input_reset();
    frame();

    inject(2u, KEY_E, 0);
    check("E gedrueckt", host_input_key(KEY_E));
    check("E gehalten", host_input_key_down(KEY_E));
    frame();
    check("E nicht mehr gedrueckt", !host_input_key(KEY_E));
    inject(1u, KEY_E, 0);
    frame();
    check("E losgelassen", !host_input_key_down(KEY_E));

    inject(2u, KEY_ESCAPE, 0);
    check("ESC kommt an", host_input_key(KEY_ESCAPE));
    inject(1u, KEY_ESCAPE, 0);
    frame();

    inject(2u, KEY_P, 0);
    check("P (Pause) kommt an", host_input_key(KEY_P));
    inject(1u, KEY_P, 0);
    frame();
    inject(2u, KEY_F2, 0);
    check("F2 (Neustart) kommt an", host_input_key(KEY_F2));
    inject(1u, KEY_F2, 0);
    frame();

    inject(7u, 40, 20);
    Vector2 mouse = host_input_mouse();
    check("Mausposition", mouse.x == 40.0f && mouse.y == 20.0f);
    inject(8u, 0, 1);
    check("Mausrad", host_input_wheel() != 0.0f);
    frame();

    host_world_view_t view = { 0 };
    host_camera_set(&view.camera, 2064.0f, 1296.0f, HOST_CAMERA_100);
    float before = view.camera.center_y;
    inject(2u, KEY_W, 0);
    host_world_view_input(&view, host_layout_for(1280, 720));
    check("W bewegt nach oben", view.camera.center_y < before);
    inject(1u, KEY_W, 0);
    frame();

    FILE *file = fopen(UX_INJECT_JSON, "wb");
    if (file) {
        fprintf(file, "{\n  \"slice\": \"UX-Inject\",\n  \"raylib\": \"%s\",\n"
                "  \"checks\": %d,\n  \"fehler\": %d\n}\n",
                RAYLIB_VERSION, geprueft, fehler);
        fclose(file);
    }
    CloseWindow();
    if (fehler) {
        fprintf(stderr, "BLOCK: UX-Inject %d von %d\n", fehler, geprueft);
        return 1;
    }
    printf("UX-INJECT PASS %d echte Raylib-Events, raylib %s\n",
           geprueft, RAYLIB_VERSION);
    return 0;
}
