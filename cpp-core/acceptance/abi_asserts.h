#ifndef SIMCORE_ABI_ASSERTS_H
#define SIMCORE_ABI_ASSERTS_H

/* Gemessen am 03.12.2026 auf x86_64 mit cc -std=c11. Die Werte sind die
   Schnittstelle zu ctypes, Host und spaeter JNI/WASM; ein Bruch muss den
   Build stoppen, nicht den Adapter. */
#include <limits.h>
#include <stddef.h>
#include <stdint.h>

_Static_assert(CHAR_BIT == 8, "8-Bit-Bytes");
_Static_assert(sizeof(int32_t) == 4, "int32_t ist 4 Byte");
_Static_assert(sizeof(int64_t) == 8, "int64_t ist 8 Byte");
_Static_assert(sizeof(uint64_t) == 8, "uint64_t ist 8 Byte");
_Static_assert(sizeof(simcore_command_t_payload) == 40, "ABI Command-Payload");
_Static_assert(offsetof(simcore_command_t_payload, arg1) == 8, "ABI Command arg1");
_Static_assert(sizeof(simcore_config_t) == 56, "ABI Config");
_Static_assert(sizeof(simcore_command_t) == 4, "ABI Command-Id");

#endif /* SIMCORE_ABI_ASSERTS_H */
