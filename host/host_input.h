#ifndef HOST_INPUT_H_INCLUDED
#define HOST_INPUT_H_INCLUDED

#include "raylib.h"

#include <stdbool.h>

/* Eingabe-Abstraktion. Im Fenster liest sie Raylib; im Tastencheck wird ein
   Zustand gesetzt, damit die Bindungen ohne echte Events pruefbar sind.
   Der Replay-Zustand ist global und wird vor jedem Check zurueckgesetzt. */
bool host_input_key(int key);
bool host_input_key_down(int key);
float host_input_wheel(void);
Vector2 host_input_mouse(void);
bool host_input_mouse_pressed(int button);
float host_input_frame_time(void);

void host_input_reset(void);
void host_input_set_key(int key);
void host_input_set_down(int key);
void host_input_set_wheel(float wheel);
void host_input_set_mouse(Vector2 mouse);
void host_input_set_frame_time(float seconds);

#endif /* HOST_INPUT_H_INCLUDED */
