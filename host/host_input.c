#include "host_input.h"

static bool replay = false;
static int key = 0;
static int down = 0;
static float wheel = 0.0f;
static Vector2 mouse = { 0.0f, 0.0f };
static float frame_time = 1.0f / 60.0f;

void host_input_reset(void) {
    replay = false;
    key = 0;
    down = 0;
    wheel = 0.0f;
    mouse = (Vector2){ 0.0f, 0.0f };
    frame_time = 1.0f / 60.0f;
}

void host_input_set_key(int value) { replay = true; key = value; }
void host_input_set_down(int value) { replay = true; down = value; }
void host_input_set_wheel(float value) { replay = true; wheel = value; }
void host_input_set_mouse(Vector2 value) { replay = true; mouse = value; }
void host_input_set_frame_time(float seconds) { replay = true; frame_time = seconds; }

bool host_input_key(int value) {
    return replay ? key == value : IsKeyPressed(value);
}

bool host_input_key_down(int value) {
    return replay ? down == value : IsKeyDown(value);
}

float host_input_wheel(void) {
    return replay ? wheel : GetMouseWheelMove();
}

Vector2 host_input_mouse(void) {
    return replay ? mouse : GetMousePosition();
}

bool host_input_mouse_pressed(int button) {
    return replay ? false : IsMouseButtonPressed(button);
}

float host_input_frame_time(void) {
    return replay ? frame_time : GetFrameTime();
}
