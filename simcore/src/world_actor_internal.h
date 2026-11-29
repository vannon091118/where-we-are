/* Regeln für Bürger und Geschosse. Reine Konstanten; world_internal.h bleibt
   dadurch unter der Hotzone. */
#ifndef WORLD_ACTOR_INTERNAL_H
#define WORLD_ACTOR_INTERNAL_H

#include <stdint.h>

/* Tagesregel der Bürger: Reisedauer, Ess- und Ruhezeit in Ticks. */
#define CITIZEN_TRAVEL_TICKS 6
#define CITIZEN_EAT_TICKS 8
#define CITIZEN_REST_BASE_TICKS 6
#define CITIZEN_BLOCKED_TICKS 6
#define CITIZEN_REST_PER_TICK 200
#define CITIZEN_WORK_CYCLE 100
/* Eine Ladung je abgeschlossenem Zyklus, in Milli-Einheiten wie die Lots. */
#define CITIZEN_WORK_YIELD 1000

/* Geschosse: Festkomma-Kacheln, waagerechte Geschwindigkeit je Tick,
   Schwerkraft senkrecht; der Bogen zielt auf PROJECTILE_AIM_HEIGHT. */
#define SIMCORE_MAX_PROJECTILES 8u
#define PROJECTILE_SPEED INT64_C(300000)
#define PROJECTILE_SPEED_MAX INT64_C(900000)
#define PROJECTILE_GRAVITY INT64_C(40000)
#define PROJECTILE_LAUNCH_HEIGHT INT64_C(1000000)
#define PROJECTILE_AIM_HEIGHT INT64_C(500000)
#define PROJECTILE_HIT_RADIUS INT64_C(100000)
#define PROJECTILE_LIFT_MAX INT64_C(600000)
#define PROJECTILE_MAX_TICKS INT64_C(600)
#define PROJECTILE_RESULT_HIT 1
#define PROJECTILE_RESULT_GROUND 2
#define PROJECTILE_RESULT_WHIFF 3

#endif /* WORLD_ACTOR_INTERNAL_H */
