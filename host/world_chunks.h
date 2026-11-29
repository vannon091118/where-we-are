#ifndef HOST_WORLD_CHUNKS_H_INCLUDED
#define HOST_WORLD_CHUNKS_H_INCLUDED

#include "simcore.h"
#include "world_view.h"

/* Sichtbare Chunks backen und zeichnen. Der Bake liest die Kernkarte; der
   Host erzeugt keine Felder und keine Regel. Die Welt wird nur gelesen, um
   belegte Stättenfelder von der Streuung auszunehmen. */
void host_world_chunks_ensure(host_world_view_t *view,
                              const simcore_field_view_t *field,
                              simcore_world_t *world);
void host_world_chunks_draw(host_world_view_t *view);
/* Wasser und Gras im Wind bleiben bewegt und werden je Frame gezeichnet. */
void host_world_chunks_draw_animated(host_world_view_t *view,
                                     const simcore_field_view_t *field,
                                     float elapsed_seconds);

#endif /* HOST_WORLD_CHUNKS_H_INCLUDED */
