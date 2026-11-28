/* M3.2: Sequenzdatei lesen und JSON-Text schreiben. Keine Simcore-Regel. */
#include "m32_io.h"

#include <stdio.h>
#include <string.h>

#define MAX_COMMANDS 8

void host_m32_json_text(FILE *f, const char *text) {
    fputc('"', f);
    for (const unsigned char *p = (const unsigned char *)(text ? text : ""); *p; ++p) {
        if (*p == '"' || *p == '\\') {
            fputc('\\', f);
            fputc(*p, f);
        } else if (*p < 0x20) {
            fprintf(f, "\\u%04x", *p);
        } else {
            fputc(*p, f);
        }
    }
    fputc('"', f);
}

bool host_m32_read_commands(const char *path, char commands[][64],
                            int *out_count) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "BLOCK: Sequenzdatei %s\n", path);
        return false;
    }
    char line[128];
    int count = 0;
    while (fgets(line, sizeof(line), f)) {
        size_t len = strlen(line);
        while (len && (line[len - 1] == '\n' || line[len - 1] == '\r')) {
            line[--len] = 0;
        }
        if (!line[0] || line[0] == '#') continue;
        int value1 = 0;
        int value2 = 0;
        char name[24] = "";
        if (sscanf(line, "%23s %d %d", name, &value1, &value2) < 2) {
            fprintf(stderr, "BLOCK: Command %s\n", line);
            fclose(f);
            return false;
        }
        if (count >= MAX_COMMANDS) {
            fprintf(stderr, "BLOCK: zu viele Commands\n");
            fclose(f);
            return false;
        }
        if (strcmp(name, "tick") == 0) {
            snprintf(commands[count], 64, "tick %d", value1);
        } else if (strcmp(name, "work") == 0) {
            snprintf(commands[count], 64, "work %d %d", value1, value2);
        } else {
            fprintf(stderr, "BLOCK: Command nicht erlaubt: %s\n", name);
            fclose(f);
            return false;
        }
        count++;
    }
    fclose(f);
    *out_count = count;
    return count > 0;
}
