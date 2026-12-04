/* Kommando `newworld`: sichtbarer Einstieg als Beweislauf ohne Fenster.
   Gibt 1 zurueck, wenn die Zeile das Kommando war, sonst 0. */
#ifndef SIMCORE_CLI_NEW_WORLD_H
#define SIMCORE_CLI_NEW_WORLD_H

#include "simcore.h"

int cli_new_world_command(const char *line, simcore_world_t **world);

#endif
