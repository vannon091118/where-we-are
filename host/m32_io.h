/* Sequenzdatei und JSON-Text für den M3.2-Runner. */
#ifndef HOST_M32_IO_H
#define HOST_M32_IO_H

#include <stdbool.h>
#include <stdio.h>

bool host_m32_read_commands(const char *path, char commands[][64],
                            int *out_count);
void host_m32_json_text(FILE *f, const char *text);

#endif
