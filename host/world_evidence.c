/* P4-Beleg schreiben: eine Datei, ein Lauf, dieselben Bytes auf Windows und
   Linux. Die Zahlen kommen aus dem Lauf; die Projektionswerte rechnet dieselbe
   Formel, die gezeichnet wird, nicht eine nachgetragene Kopie. */
#include "world_evidence.h"

#include "evidence_time.h"
#include "field_geometry.h"
#include "simcore_field.h"

#include <stdio.h>
#include <string.h>

static void projection_json(FILE *f, float click_world_y) {
    fprintf(f, "  \"projection\": {\"model\": \"oval\", \"wrapX\": true, "
               "\"clampY\": true, \"squeezeAtClick\": %.3f, "
               "\"squeezeAtPole\": %.3f, \"wrapZoom\": %.2f, "
               "\"field\": [%d, %d]},\n",
            (double)host_map_squeeze(click_world_y),
            (double)host_map_squeeze(0.0f), (double)HOST_MAP_WRAP_ZOOM,
            (int)SIMCORE_REGION_FIELD_COLS, (int)SIMCORE_REGION_FIELD_ROWS);
}

bool host_world_write_evidence(const char *before, const char *after,
                               const char *digest, const world_shot_t shots[3],
                               uint32_t selected, float click_world_x,
                               float click_world_y, float click_view_x,
                               float click_view_y) {
    /* Binaer schreiben: .gitattributes haelt die Beleg-JSONs auf LF, damit
       Windows und Linux dieselben Bytes erzeugen. */
    FILE *f = fopen(WORLD_JSON, "wb");
    if (!f) return false;
    fprintf(f, "{\n");
    fprintf(f, "  \"slice\": \"P4\",\n");
    fprintf(f, "  \"seed\": %llu,\n",
            (unsigned long long)SIMCORE_REFERENCE_SEED);
    fprintf(f, "  \"hashBefore\": \"%s\",\n", before);
    fprintf(f, "  \"hashAfter\": \"%s\",\n", after);
    fprintf(f, "  \"sameHash\": %s,\n",
            before && after && !strcmp(before, after) ? "true" : "false");
    fprintf(f, "  \"terrainDigest\": \"%s\",\n", digest);
    fprintf(f, "  \"canvas\": \"480x270\",\n  \"window\": \"%dx%d\",\n", WORLD_W, WORLD_H);
    fprintf(f, "  \"scale\": 2,\n  \"clock\": %.2f,\n", (double)HOST_EVIDENCE_SECONDS);
    fprintf(f, "  \"clockSource\": \"HOST_EVIDENCE_SECONDS, kein GetTime\",\n"
               "  \"filters\": \"POINT fuer Welt, Chunks und Figuren\",\n");
    fprintf(f, "  \"chunk\": \"16x16 Felder, 256x256 Texel\",\n");
    projection_json(f, click_world_y);
    fprintf(f, "  \"seam\": \"%s/raylib-t2-seam.png\",\n", WORLD_OUT);
    fprintf(f, "  \"views\": [\n");
    for (int i = 0; i < 3; ++i) {
        fprintf(f, "    {\"name\": \"%s\", \"zoom\": %.2f, "
                   "\"camera\": [%.1f, %.1f], \"path\": \"%s\"}%s\n",
                shots[i].name, shots[i].zoom, shots[i].center_x,
                shots[i].center_y, shots[i].path, i == 2 ? "" : ",");
    }
    fprintf(f, "  ],\n");
    fprintf(f, "  \"click\": {\"world\": [%.1f, %.1f], \"view\": [%.1f, %.1f], \"site\": %u},\n",
            click_world_x, click_world_y, click_view_x, click_view_y, selected);
    fprintf(f, "  \"selection\": \"Anzeigezustand, nicht im Hash\",\n");
    fprintf(f, "  \"dusk\": \"%s/raylib-p4-dusk.png\", \"light\": \"Mittag und Abend\"\n",
            WORLD_OUT);
    fprintf(f, "}\n");
    fclose(f);
    return true;
}
