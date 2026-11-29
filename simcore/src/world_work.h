#ifndef WORLD_WORK_H
#define WORLD_WORK_H

#include "world_internal.h"

/* Einzelarbeit (M1): eine Person versucht, eine Last an einer Stätte zu bewegen
   (lift/carry/push/pull). Kraft aus Masse, Reibung und Grund; prüft Stärke und
   Ausdauer, erhöht Ermüdung bei Erfolg, lehnt überlastete Orders ab. */
simcore_result_t work_order(
    simcore_world_t *world, uint32_t citizen_id, uint32_t site_id,
    uint32_t mode);

/* Gemeinsame Arbeit (M2): mehrere Bürger bewegen gemeinsam eine Last.
   Kräfte addieren sich, Ermüdung wird verteilt. */
simcore_result_t shared_work(
    simcore_world_t *world, uint32_t first_citizen, uint32_t count,
    uint32_t site_id, uint32_t mode);

/* Ressourcen-Physik anmelden (M0): Masse, Volumen, abgeleitete Dichte. */
simcore_result_t define_resource(
    simcore_world_t *world, uint32_t resource_id,
    int64_t mass_milli, int64_t volume_milli);

#endif /* WORLD_WORK_H */
