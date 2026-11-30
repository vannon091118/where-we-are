#ifndef HOST_SAVE_STORE_H
#define HOST_SAVE_STORE_H

#include "simcore.h"

#include <stdbool.h>
#include <stddef.h>

#define HOST_SAVE_SLOTS 3
#define HOST_SAVE_PATH_MAX 512

/* Desktop-SaveStore: ein Slot ist eine Datei im lokalen Datenverzeichnis.
   Geschrieben wird zuerst in eine temporaere Datei und erst nach fsync
   atomar ersetzt; ein Abbruch hinterlaesst den vorherigen Stand. */
void host_save_store_set_dir(const char *dir);
const char *host_save_store_dir(void);
bool host_save_store_path(int slot, char *out, size_t cap);
bool host_save_store_exists(int slot);
bool host_save_store_save(const simcore_world_t *world, int slot,
                          char *notice, size_t notice_size);
/* Testpfad: bricht nach dem Temp-Schreiben ab, vor dem atomaren Ersatz. */
bool host_save_store_save_with_abort(const simcore_world_t *world, int slot,
                                     bool abort_before_replace,
                                     char *notice, size_t notice_size);
bool host_save_store_load(simcore_world_t *world, int slot,
                          char *notice, size_t notice_size);
simcore_result_t host_save_store_last_result(void);

#endif /* HOST_SAVE_STORE_H */
