/* Startschnittstelle der Zeilen-CLI. Gibt 1 zurueck, wenn die Zeile das
   Kommando `start` war (auch bei Fehlerausgabe), sonst 0. */
#ifndef SIMCORE_CLI_START_H
#define SIMCORE_CLI_START_H

#include "simcore.h"

int cli_start_command(const char *line, simcore_world_t **world);

#endif
