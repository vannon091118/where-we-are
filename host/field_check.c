/* T2/D-81: Der Host prueft seine eigene Naht. Kein Fenster, kein Bild: die
   Kamera laeuft ueber den Rand, klemmt am Pol, und die Projektion rechnet den
   Klick zurueck. Der Kern-Sampler hat seine eigene Gruppe in test_field.c. */
#include "field_check.h"
#include "camera.h"
#include "field_geometry.h"
#include "generated_content.h"

#include <math.h>
#include <stdio.h>

static int failures;

static void check(const char *name, int ok) {
    printf("TEST: %s ... %s\n", name, ok ? "PASS" : "FAIL");
    if (!ok) failures += 1;
}

static int near(float left, float right) {
    return fabsf(left - right) <= 0.01f;
}

int host_run_field_check(void) {
    failures = 0;
    host_camera_t camera;
    host_camera_set(&camera, HOST_WORLD_CENTER_X,
                    HOST_WORLD_HEIGHT * 0.5f, HOST_CAMERA_100);

    host_camera_pan(&camera, HOST_WORLD_WIDTH, 0.0f);
    check("camera wraps a full turn without moving",
          near(camera.center_x, HOST_WORLD_CENTER_X));

    host_camera_pan(&camera, HOST_WORLD_WIDTH * 3.0f + 123.0f, 0.0f);
    check("camera wraps past the edge onto the other side",
          near(camera.center_x, HOST_WORLD_CENTER_X + 123.0f));

    host_camera_set(&camera, 100.0f, -5000.0f, HOST_CAMERA_100);
    float north = camera.center_y;
    host_camera_set(&camera, 100.0f, 99999.0f, HOST_CAMERA_100);
    float south = camera.center_y;
    check("camera clamps at the north pole instead of wrapping",
          near(north, (float)HOST_VIEW_H * 0.5f
              / host_camera_vpx_per_world(&camera)));
    check("camera clamps at the south pole instead of wrapping",
          near(south, HOST_WORLD_HEIGHT
              - (float)HOST_VIEW_H * 0.5f
                  / host_camera_vpx_per_world(&camera)));

    host_camera_set(&camera, 0.0f, HOST_WORLD_HEIGHT * 0.5f, HOST_CAMERA_100);
    int seam = 1;
    for (int step = 0; step < 3; ++step) {
        float world_y = 320.0f + (float)step * 960.0f;
        Vector2 left = host_camera_world_to_view(&camera, 0.0f, world_y);
        Vector2 right = host_camera_world_to_view(&camera, HOST_WORLD_WIDTH,
                                                  world_y);
        if (!near(left.x, right.x)) seam = 0;
    }
    check("the projection draws both cut edges at the same point", seam);

    float equator = host_map_squeeze(HOST_WORLD_HEIGHT * 0.5f);
    float pole = host_map_squeeze(FIELD_WORLD * 0.5f);
    float north_row = host_map_squeeze(HOST_WORLD_HEIGHT * 0.25f);
    float south_row = host_map_squeeze(HOST_WORLD_HEIGHT * 0.75f);
    check("the equator is not squeezed", near(equator, 1.0f));
    check("the poles are squeezed into the oval", pole < 0.2f);
    check("the oval is symmetric around the equator",
          near(north_row, south_row));

    int round_trip = 1;
    for (int row = 0; row < 3; ++row) {
        float world_y = 320.0f + (float)row * 960.0f;
        for (int col = 0; col < 3; ++col) {
            float world_x = 64.0f + (float)col * 1984.0f;
            Vector2 view = host_camera_world_to_view(&camera, world_x, world_y);
            Vector2 back = host_camera_view_to_world(&camera, view);
            if (fabsf(host_field_wrap_delta(back.x - world_x)) > 0.5f
                || fabsf(back.y - world_y) > 0.5f) {
                round_trip = 0;
            }
        }
    }
    check("a click under the oval lands on the field it shows", round_trip);

    check("a click left of the map picks the last column",
          host_field_col_at(-1.0f) == SIMCORE_REGION_FIELD_COLS - 1);
    check("a click above the map picks the north pole",
          host_field_row_at(-1.0f) == 0);
    check("a click below the map picks the south pole",
          host_field_row_at(HOST_WORLD_HEIGHT + 5.0f)
              == SIMCORE_REGION_FIELD_ROWS - 1);

    check("the content seed is the reference seed",
          (uint64_t)HOST_SEED == simcore_seed_reference());
    check("a player seed differs from the reference seed",
          simcore_seed_player((uint64_t)HOST_SEED)
              != simcore_seed_reference());

    printf("FIELD: %s (%d offen)\n", failures ? "BLOCK" : "PASS", failures);
    return failures ? 1 : 0;
}
