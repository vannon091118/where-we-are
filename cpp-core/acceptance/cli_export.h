#ifndef SIMCORE_CLI_EXPORT_H
#define SIMCORE_CLI_EXPORT_H

#include "simcore.h"

/* Native Exporte der Abnahme-CLI: Save-SHA und Agent-Views. Getrennt von
   simcore_cli.c, damit die Hotzone der CLI nicht waechst. */
void cli_emit_savecheck(simcore_world_t *world);
void cli_emit_views(simcore_world_t *world);

#endif /* SIMCORE_CLI_EXPORT_H */
