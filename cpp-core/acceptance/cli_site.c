/* Stättenbefehle der Abnahme: freien Boden bebauen und die Baukosten abfragen.
   Die Regel liegt im Kern (world_sites.c); hier steht nur das Auspacken. */
#include "state_json.h"

#include <stdio.h>
#include <string.h>

int handle_site_command(simcore_world_t *world, char *name, const char *line) {
    if (strcmp(name, "buildsite") == 0) {
        long long site = 0;
        sscanf(line, "%23s %lld", name, &site);
        emit_status(simcore_raise_site(world, (uint32_t)((site > 0) ? site : 0)));
        return 1;
    }
    if (strcmp(name, "sitecosts") == 0) {
        emit_site_costs();
        return 1;
    }
    return 0;
}
