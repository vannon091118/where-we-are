/* Startschnittstelle der Zeilen-CLI. Gibt 1 zurueck, wenn die Zeile das
   Kommando `start` war (auch bei Fehlerausgabe), sonst 0. */
#ifndef SIMCORE_CLI_START_H
#define SIMCORE_CLI_START_H

#include "simcore.h"

int cli_start_command(const char *line, simcore_world_t **world);

/* Startbedingungen Jahr 0 aus content/kernel.json; ein Ort fuer diese Werte. */
simcore_config_t cli_start_config(uint64_t seed);

#endif
