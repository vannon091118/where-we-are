#ifndef HOST_CPU_PLAYER_H_INCLUDED
#define HOST_CPU_PLAYER_H_INCLUDED

#include "simcore.h"

/* CPU-Spieler: rekrutiert, verteilt Arbeit, baut, beansprucht Land und
   schreibt die Langzeit-Welt fort. Alles laeuft als Kern-Command. */
void host_playthrough_cpu_step(simcore_world_t *world);
void host_playthrough_cpu_reset(void);

#endif /* HOST_CPU_PLAYER_H_INCLUDED */
