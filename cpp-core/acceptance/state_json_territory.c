/* Territoriale Ressourcen als Lesart: je eigener Region der Rohstoff, den sie
   taeglich ins Lager legt. Der Ertrag steht im Kern, die Seite rechnet nichts. */
#include "state_json.h"

#include <inttypes.h>
#include <stdio.h>

void print_territory_json(const simcore_world_t *world) {
    printf(",\"territory\":[");
    uint32_t territory = 0;
    simcore_get_territory_count(world, &territory);
    for (uint32_t i = 0; i < territory; ++i) {
        simcore_territory_view_t yield = { 0 };
        if (simcore_get_territory(world, i, &yield) != SIMCORE_OK) {
            continue;
        }
        printf("%s{\"region\":%" PRIu32 ",\"resource\":%" PRId32 ",\"amount\":%" PRId64 "}",
               i ? "," : "", yield.region, yield.resource, yield.amount);
    }
    printf("]");
}
