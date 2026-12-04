/* Chronik im Host: Anzeige und Beleg lesen denselben Kernzustand.
   Es gibt hier keinen zweiten Zaehler und keine eigene Geschichte; jede Zeile
   kommt aus simcore_get_history, die Zahl aus simcore_get_history_count. */
#include "history_panel.h"

#include "font.h"
#include "view.h"

#include <stdio.h>

#define PANEL_W 250.0f
#define PANEL_X 4.0f
#define PANEL_ROW_H 10

static bool world_ready_panel(const simcore_world_t *world) {
    return world != NULL && host_font_ready();
}

static bool history_count(const simcore_world_t *world, uint32_t *out) {
    if (simcore_get_history_count(world, out) != SIMCORE_OK) {
        return false;
    }
    return true;
}

size_t host_history_fill(const simcore_world_t *world,
                         simcore_history_view_t *out, size_t max) {
    if (!world || !out) return 0;
    uint32_t count = 0;
    if (!history_count(world, &count)) return 0;
    size_t rows = count < max ? (size_t)count : max;
    size_t written = 0;
    for (size_t i = 0; i < rows; ++i) {
        simcore_history_view_t entry = { 0, 0, 0, 0 };
        if (simcore_get_history(world, (uint32_t)i, &entry) != SIMCORE_OK) {
            break;
        }
        out[written++] = entry;
    }
    return written;
}

const char *host_history_kind_label(int32_t kind) {
    switch (kind) {
        case SIMCORE_HISTORY_FOUNDING: return "Gruendung";
        case SIMCORE_HISTORY_WAR: return "Krieg";
        case SIMCORE_HISTORY_COLLAPSE: return "Zusammenbruch";
        case SIMCORE_HISTORY_SECESSION: return "Abtretung";
        case SIMCORE_HISTORY_ARRIVAL: return "Ankunft";
        case SIMCORE_HISTORY_DISASTER: return "Unglueck";
        default: return "Ereignis";
    }
}

bool host_history_text(const simcore_world_t *world, uint32_t index,
                       char *out, size_t size) {
    if (!world || !out || size == 0) return false;
    simcore_history_view_t entry = { 0, 0, 0, 0 };
    if (simcore_get_history(world, index, &entry) != SIMCORE_OK) {
        return false;
    }
    snprintf(out, size, "Jahr %d  %s  Region %d  Fraktion %d",
             (int)entry.year, host_history_kind_label(entry.kind),
             (int)entry.region, (int)entry.faction);
    return true;
}

void host_history_panel_draw(const simcore_world_t *world) {
    if (!world_ready_panel(world)) return;
    uint32_t count = 0;
    if (!history_count(world, &count)) return;
    int32_t jahr = 0;
    if (simcore_get_year(world, &jahr) != SIMCORE_OK) jahr = 0;
    int rows = (int)(count < (uint32_t)HOST_HISTORY_ROWS
                     ? count : HOST_HISTORY_ROWS);
    int height = 16 + rows * PANEL_ROW_H + 4;
    int y = HOST_VIEW_H - height - 4;
    char line[128];
    DrawRectangle((int)PANEL_X, y, (int)PANEL_W, height,
                  (Color){ 8, 10, 14, 200 });
    DrawRectangleLines((int)PANEL_X, y, (int)PANEL_W, height,
                       (Color){ 70, 64, 48, 255 });
    snprintf(line, sizeof(line), "CHRONIK  Jahr %d  %u Zeilen",
             (int)jahr, count);
    host_font_draw(line, PANEL_X + 4.0f, (float)(y + 3), 8,
                   (Color){ 232, 196, 108, 255 });
    for (int i = 0; i < rows; ++i) {
        char text[HOST_HISTORY_TEXT];
        if (!host_history_text(world, (uint32_t)i, text, sizeof(text))) break;
        host_font_draw(text, PANEL_X + 4.0f,
                       (float)(y + 13 + i * PANEL_ROW_H), 8,
                       (Color){ 200, 204, 210, 255 });
    }
}

bool host_history_json(FILE *fh, const simcore_world_t *world) {
    if (!fh || !world) return false;
    uint32_t count = 0;
    if (!history_count(world, &count)) return false;
    int32_t jahr = 0;
    if (simcore_get_year(world, &jahr) != SIMCORE_OK) return false;
    size_t rows = count < (uint32_t)HOST_HISTORY_ROWS
                  ? (size_t)count : (size_t)HOST_HISTORY_ROWS;
    fprintf(fh, "  \"chronikJahr\": %d,\n"
                "  \"chronikZeilen\": %u,\n"
                "  \"chronik\": [\n", (int)jahr, count);
    for (size_t i = 0; i < rows; ++i) {
        simcore_history_view_t entry = { 0, 0, 0, 0 };
        if (simcore_get_history(world, (uint32_t)i, &entry) != SIMCORE_OK) {
            return false;
        }
        fprintf(fh, "    {\"jahr\": %d, \"art\": %d, \"region\": %d, "
                    "\"fraktion\": %d}%s\n",
                (int)entry.year, (int)entry.kind, (int)entry.region,
                (int)entry.faction, i + 1 < rows ? "," : "");
    }
    fprintf(fh, "  ],\n");
    return true;
}
