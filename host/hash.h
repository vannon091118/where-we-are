#ifndef HOST_HASH_H
#define HOST_HASH_H

#include <stddef.h>
#include <stdint.h>

/* Standard SHA-256 for pixel baselines, independent of the core hash. */
void host_sha256(const uint8_t *data, size_t len, uint8_t out[32]);

#endif /* HOST_HASH_H */
