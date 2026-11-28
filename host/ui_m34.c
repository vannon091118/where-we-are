/* M3.4: sichtbare Bedürfnis- und Wissensfläche.
   Alle Zahlen sind Lesarten aus simcore_*; die Fläche erzeugt keine Buchung. */
#include "ui_m34.h"
#include "font.h"
#include "generated_content.h"
#include "ui_dump.h"
#include "ui_shared.h"

#include <stdio.h>
#include <string.h>

#define VIEW_W 480
#define VIEW_H 270
#define PERSON_TOP 64.0f
#define PERSON_STEP 24.0f

Rectangle host_m34_person_rect(uint32_t index) {
    return (Rectangle){ 12, PERSON_TOP + (float)index * PERSON_STEP, 288, 20 };
}

static const char *care_level(int32_t level) {
    switch (level) {
    case 0: return "ruhig";
    case 1: return "knapp";
    case 2: return "Hunger";
    case 3: return "Schwaeche";
    default: return "Sterben";
    }
}

static const char *phase_label(const char *notice) {
    if (!notice || !notice[0]) return "BEDARF";
    if (strcmp(notice, "mahlzeit") == 0) return "MAHLZEIT";
    if (strcmp(notice, "wissen") == 0) return "WISSEN";
    return "BEDARF";
}

static void tab(const char *id, Rectangle r, const char *text, bool focused,
                bool disabled, const char *reason) {
    Color border = focused ? C_GOLD : (disabled ? C_DIM : C_LINE);
    DrawRectangleRec(r, focused ? (Color){ 45, 55, 66, 255 } : C_CARD);
    DrawRectangleLinesEx(r, 1, border);
    host_font_draw(text, r.x + 5, r.y + 3, 8,
                   disabled ? C_DIM : (focused ? C_GOLD : C_TEXT));
    host_ui_dump_add(id, "button", r, text, 8, focused, disabled, reason,
                     true, r);
}

static void draw_status(const simcore_world_t *world, const char *sequence,
                        const char *notice) {
    int64_t tick = 0;
    int64_t day = 0;
    uint32_t citizens = 0;
    simcore_provisions_view_t provisions = { 0 };
    simcore_get_tick(world, &tick);
    simcore_get_day(world, &day);
    simcore_get_citizen_count(world, &citizens);
    simcore_get_provisions(world, &provisions);
    panel("status.bar", (Rectangle){ 0, 0, VIEW_W, 40 });
    label("status.title", "WHERE WE ARE", 8, 4, 120, 16, C_TEXT);
    label("status.subtitle", "M3.4 · BEDÜRFNISSE", 8, 23, 130, 8, C_MUTED);
    label("status.tick", TextFormat("TAG %lld", (long long)day), 146, 5, 80,
          8, C_MUTED);
    label("status.citizens", TextFormat("BÜRGER %u", citizens), 146, 16, 76,
          16, C_TEXT);
    label("status.store.label", "LAGER", 232, 5, 60, 8, C_MUTED);
    label("status.store", milli_text(host_total_amount(world, HOST_FOOD_RESOURCE)),
          232, 16, 68, 16, C_TEXT);
    label("status.care.label", "LAGE", 312, 5, 60, 8, C_MUTED);
    label("status.care", care_level(provisions.level), 312, 16, 68, 16,
          provisions.level > 1 ? C_GOLD : C_TEXT);
    label("status.sequence.label", "SEQUENZ", 392, 5, 60, 8, C_MUTED);
    label("status.phase", phase_label(notice), 392, 16, 80, 8, C_GOLD);
    (void)sequence;
}

static void draw_needs(const simcore_world_t *world,
                       const host_selection_t *selection) {
    panel("needs.panel", (Rectangle){ 8, 46, 300, 158 });
    label("needs.title", "BEDÜRFNISSE", 12, 50, 112, 8, C_TEXT);
    label("needs.subtitle", "HUNGER · RUHE · TAT", 128, 50, 172, 8, C_MUTED);
    uint32_t count = 0;
    simcore_get_citizen_count(world, &count);
    for (uint32_t i = 0; i < count && i < 5; ++i) {
        simcore_citizen_view_t view = { 0 };
        if (simcore_get_citizen(world, i, &view) != SIMCORE_OK) continue;
        Rectangle r = host_m34_person_rect(i);
        bool selected = selection && selection->kind == HOST_SELECT_CITIZEN
            && selection->id == view.id;
        char id[32];
        snprintf(id, sizeof(id), "m34.person.%u", view.id);
        host_ui_object_card(id, r, "person", view.id, selected);
        snprintf(id, sizeof(id), "m34.person.%u.name", view.id);
        label(id, TextFormat("P%u", view.id), r.x + 4, r.y + 1, 20, 8, C_TEXT);
        snprintf(id, sizeof(id), "m34.person.%u.hunger", view.id);
        label(id, TextFormat("HUNGER %d", view.hunger), r.x + 26, r.y + 1, 70,
              8, view.hunger >= 800 ? C_GOLD : C_MUTED);
        snprintf(id, sizeof(id), "m34.person.%u.rest", view.id);
        label(id, TextFormat("RUHE %d", view.rest), r.x + 100, r.y + 1, 66, 8,
              C_MUTED);
        snprintf(id, sizeof(id), "m34.person.%u.action", view.id);
        label(id, action_label(view.action), r.x + 170, r.y + 1, 106, 8,
              selected ? C_TEXT : C_MUTED);
    }
    label("needs.legend", "HUNGER · RUHE · TAT · AUSWAHL GOLD", 12, 182,
          288, 8, C_DIM);
}

static void draw_knowledge(const simcore_world_t *world,
                           const host_selection_t *selection) {
    simcore_knowledge_view_t knowledge = { 0 };
    simcore_provisions_view_t provisions = { 0 };
    simcore_get_knowledge(world, &knowledge);
    simcore_get_provisions(world, &provisions);
    uint32_t known = 0;
    const char *name = "noch keine";
    int64_t threshold = 0;
    for (size_t i = 0; i < HOST_DISCOVERY_COUNT; ++i) {
        simcore_discovery_view_t view = { 0 };
        if (simcore_get_discovery(world, (uint32_t)i, &view) != SIMCORE_OK)
            continue;
        if (view.id == 4) {
            known = view.known;
            threshold = view.threshold;
            if (known) name = HOST_DISCOVERIES[i].display;
        }
    }
    simcore_recipe_view_t recipe = { 0 };
    simcore_get_recipe(world, 14, &recipe);
    int64_t extraction = knowledge.pools[SIMCORE_DOMAIN_EXTRACTION - 1];
    int64_t foraging = knowledge.pools[SIMCORE_DOMAIN_FORAGING - 1];
    panel("knowledge.panel", (Rectangle){ 312, 46, 160, 158 });
    label("knowledge.title", "WISSEN", 316, 50, 64, 8, C_TEXT);
    label("knowledge.subtitle", "POOL / TAG", 380, 50, 88, 8, C_MUTED);
    label("knowledge.foraging", TextFormat("SAMMELN %s", milli_text(foraging)),
          316, 66, 152, 8, C_MUTED);
    char extraction_text[24];
    char threshold_text[24];
    snprintf(extraction_text, sizeof(extraction_text), "%s", milli_text(extraction));
    snprintf(threshold_text, sizeof(threshold_text), "%s", milli_text(threshold));
    label("knowledge.extraction",
          TextFormat("ABBAU %s / %s", extraction_text, threshold_text),
          316, 80, 152, 8, extraction >= threshold ? C_GOLD : C_MUTED);
    label("knowledge.discovery.label", "ERKENNTNIS", 316, 96, 152, 8, C_MUTED);
    label("knowledge.discovery", name, 316, 110, 152, 8,
          known ? C_GOLD : C_TEXT);
    label("knowledge.recipe.label", "REZEPT 14 · SCHACHT", 316, 126, 152, 8,
          C_MUTED);
    label("knowledge.recipe", recipe.unlocked ? "FREI" : "gesperrt", 316, 140,
          152, 8, recipe.unlocked ? C_GOLD : C_TEXT);
    label("knowledge.meal.label", "MAHLZEITEN", 316, 156, 152, 8, C_MUTED);
    label("knowledge.meal", milli_text(provisions.fed_milli), 316, 170, 72, 8,
          C_TEXT);
    label("knowledge.people.label", "AUSWAHL", 392, 156, 76, 8, C_MUTED);
    label("knowledge.people", selection && selection->id
          ? TextFormat("P%u", selection->id) : "—", 392, 170, 76, 8, C_TEXT);
    label("knowledge.food.label", "LAGER BEEREN", 316, 186, 88, 8, C_MUTED);
    label("knowledge.food", milli_text(host_total_amount(world, HOST_FOOD_RESOURCE)),
          404, 186, 64, 8, C_TEXT);
}

static void draw_toolbar(const host_selection_t *selection, const char *notice) {
    panel("m34.toolbar.panel", (Rectangle){ 8, 210, 464, 30 });
    const char *phase = phase_label(notice);
    tab("m34.tab.bedarf", (Rectangle){ 12, 214, 100, 14 }, "BEDÜRFNISSE",
        strcmp(phase, "BEDARF") == 0, false, "Hunger und Ruhe");
    tab("m34.tab.mahlzeit", (Rectangle){ 116, 214, 100, 14 }, "MAHLZEIT",
        strcmp(phase, "MAHLZEIT") == 0, false, "Buchung am Feuer");
    tab("m34.tab.wissen", (Rectangle){ 220, 214, 100, 14 }, "WISSEN",
        strcmp(phase, "WISSEN") == 0, false, "Pool und Erkenntnis");
    tab("m34.tab.karte", (Rectangle){ 324, 214, 64, 14 }, "KARTE", false, true,
        "folgt M3.5");
    tab("m34.tab.hilfe", (Rectangle){ 392, 214, 76, 14 }, "HILFE", false, true,
        "Tasten folgen");
    const char *reason = selection && selection->kind == HOST_SELECT_CITIZEN
        ? "AUSWAHL: PERSON · WISSEN AUS ECHTER ARBEIT"
        : "FOKUS: BEDÜRFNISSE · PERSON WÄHLEN";
    label("m34.toolbar.reason", reason, 12, 230, 456, 8, C_MUTED);
}

static void draw_footer(const simcore_world_t *world, const char *start_hash,
                        host_layout_t layout, const char *sequence) {
    char prefix[9] = "--------";
    for (int i = 0; i < 8 && start_hash && start_hash[i]; ++i) prefix[i] = start_hash[i];
    prefix[8] = 0;
    int64_t tick = 0;
    simcore_get_tick(world, &tick);
    label("footer.hash", TextFormat("START %s", prefix), 8, 243, 100, 8, C_DIM);
    label("footer.meta", TextFormat("M3.4 · %s · TICK %lld · PIXEL OPERATOR 8/16",
          sequence ? sequence : "S4", (long long)tick), 110, 243, 300, 8, C_DIM);
    label("footer.scale", TextFormat("SKALA %dx", layout.scale), 412, 255, 60, 8,
          C_DIM);
}

void host_draw_scene_m34(simcore_world_t *world, int ticks_done,
                         const host_selection_t *selection,
                         const char *start_hash, const char *current_hash,
                         const char *notice, host_layout_t layout,
                         const host_click_trace_t *click,
                         const char *sequence) {
    (void)ticks_done;
    (void)current_hash;
    host_ui_dump_reset();
    host_ui_dump_set_context("M3.4", sequence, selection, click);
    ClearBackground((Color){ 14, 18, 25, 255 });
    draw_status(world, sequence, notice);
    draw_needs(world, selection);
    draw_knowledge(world, selection);
    draw_toolbar(selection, notice);
    draw_footer(world, start_hash, layout, sequence);
}