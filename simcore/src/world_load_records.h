#ifndef WORLD_LOAD_RECORDS_H
#define WORLD_LOAD_RECORDS_H

#include "world_internal.h"

/* Liest die Stätte-Sätze eines Saves und prüft Kennungen und Bestände.
   `position` zeigt auf den Pufferanfang des Satzblocks und wird bei Erfolg
   hinter den letzten Satz gesetzt. Die Validierung bleibt unverändert. */
simcore_result_t world_load_sites(const uint8_t *buffer, uint32_t site_count,
                                  size_t *position,
                                  simcore_site_t sites[SIMCORE_MAX_SITES]);

#endif /* WORLD_LOAD_RECORDS_H */
