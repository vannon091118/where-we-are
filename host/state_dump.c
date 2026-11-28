/* Zustandsdump aus den Kern-Views. Keine Kopie der Simulation. */
#include "state_dump.h"
#include "generated_content.h"

#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static const char *site_key(uint32_t id) {
    for (size_t i = 0; i < HOST_SITE_COUNT; ++i) {
        if (HOST_SITES[i].id == id) return HOST_SITES[i].type_key;
    }
    return "?";
}

static const char *room_name(int32_t type) {
    switch (type) {
    case SIMCORE_ROOM_HOUSE: return "Wohnraum";
    case SIMCORE_ROOM_FIELD: return "Acker";
    case SIMCORE_ROOM_WORKSHOP: return "Werkstatt";
    case SIMCORE_ROOM_STORAGE: return "Lager";
    case SIMCORE_ROOM_ROAD: return "Weg";
    default: return "Raum";
    }
}

static int64_t site_stock(const simcore_world_t *world, uint32_t id,
                          int32_t resource) {
    int64_t value = 0;
    if (resource >= 0) {
        simcore_get_site_resource(world, id, (simcore_resource_t)resource,
                                  &value);
    }
    return value;
}

static void json_text(FILE *f, const char *text) {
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

bool host_write_state_json_ex(const char *path, const simcore_world_t *world,
                              const char *hash, const char *sequence,
                              const char *const *commands,
                              uint32_t command_count,
                              const host_selection_t *selection) {
    FILE *f = fopen(path, "wb");
    if (!f) return false;
    int64_t tick = 0, day = 0;
    uint32_t selected = 0, citizens = 0, sites = 0, rooms = 0, regions = 0;
    simcore_get_tick(world, &tick);
    simcore_get_day(world, &day);
    simcore_get_selected_citizen(world, &selected);
    simcore_get_citizen_count(world, &citizens);
    simcore_get_site_count(world, &sites);
    simcore_get_room_count(world, &rooms);
    simcore_get_region_count(world, &regions);
    simcore_provisions_view_t provisions = { 0 };
    simcore_status_view_t status = { 0 };
    simcore_pressure_view_t pressure = { 0 };
    simcore_threat_view_t threat = { 0 };
    simcore_knowledge_view_t knowledge = { 0 };
    simcore_get_provisions(world, &provisions);
    simcore_get_status(world, &status);
    simcore_get_pressure(world, &pressure);
    simcore_get_threat(world, &threat);
    simcore_get_knowledge(world, &knowledge);

    fputs("{\n  \"sequence\": ", f);
    json_text(f, sequence ? sequence : "S0");
    fputs(",\n  \"commands\": [", f);
    for (uint32_t i = 0; i < command_count; ++i) {
        if (i) fputs(", ", f);
        json_text(f, commands[i]);
    }
    fprintf(f,
            "],\n  \"tick\": %lld,\n  \"day\": %lld,\n  \"selected\": %u,\n",
            (long long)tick, (long long)day, selected);
    fputs("  \"selection\": {\"kind\": ", f);
    json_text(f, host_select_kind_key(selection ? selection->kind : HOST_SELECT_NONE));
    fprintf(f, ", \"id\": %u},\n", selection ? selection->id : 0);
    fprintf(f, "  \"hash\": \"%s\",\n  \"citizens\": [\n", hash ? hash : "");
    for (uint32_t i = 0; i < citizens; ++i) {
        simcore_citizen_view_t c = { 0 };
        if (simcore_get_citizen(world, i, &c) != SIMCORE_OK) continue;
        fprintf(f,
                "    {\"id\": %u, \"name\": \"Person %u\", \"hunger\": %d, "
                "\"rest\": %d, \"action\": %d, \"ticksLeft\": %d, "
                "\"workplace\": %u, \"workProgress\": %d, \"workCycles\": %u, "
                "\"workRecipe\": %u}",
                c.id, c.id, c.hunger, c.rest, c.action, c.ticks_left,
                c.workplace, c.work_progress, c.work_cycles, c.work_recipe);
        if (i + 1 < citizens) fputc(',', f);
        fputc('\n', f);
    }
    fputs("  ],\n  \"sites\": [\n", f);
    for (uint32_t i = 0; i < sites; ++i) {
        uint32_t type = 0;
        int32_t x = 0, y = 0;
        uint32_t id = i + 1;
        simcore_get_site_info(world, id, &type, &x, &y);
        (void)type;
        fprintf(f,
                "    {\"id\": %u, \"type\": \"%s\", \"x\": %d, \"y\": %d, "
                "\"primary\": %d, \"stock\": %lld}",
                id, site_key(id), x, y,
                HOST_SITES[i].primary_resource,
                (long long)site_stock(world, id,
                                      HOST_SITES[i].primary_resource));
        if (i + 1 < sites) fputc(',', f);
        fputc('\n', f);
    }
    fputs("  ],\n  \"rooms\": [\n", f);
    for (uint32_t i = 0; i < rooms; ++i) {
        simcore_room_view_t r = { 0 };
        if (simcore_get_room(world, i, &r) != SIMCORE_OK) continue;
        simcore_room_type_view_t type = { 0 };
        simcore_get_room_type(r.type, &type);
        fprintf(f,
                "    {\"id\": %u, \"type\": %d, \"typeName\": \"%s\", "
                "\"col\": %d, \"row\": %d, \"width\": %d, \"height\": %d, "
                "\"costBranch\": %d, \"costStone\": %d}",
                r.id, r.type, room_name(r.type), r.col, r.row, r.width,
                r.height, type.cost_branch, type.cost_stone);
        if (i + 1 < rooms) fputc(',', f);
        fputc('\n', f);
    }
    fputs("  ],\n  \"resources\": [\n", f);
    for (size_t i = 0; i < HOST_RESOURCE_COUNT; ++i) {
        int64_t amount = 0;
        simcore_get_resource(world, (simcore_resource_t)HOST_RESOURCES[i].id,
                             &amount);
        fprintf(f, "    {\"id\": %d, \"key\": ", HOST_RESOURCES[i].id);
        json_text(f, HOST_RESOURCES[i].key);
        fprintf(f, ", \"amount\": %lld}", (long long)amount);
        if (i + 1 < HOST_RESOURCE_COUNT) fputc(',', f);
        fputc('\n', f);
    }
    fputs("  ],\n  \"regions\": [\n", f);
    for (uint32_t i = 0; i < regions; ++i) {
        simcore_region_view_t r = { 0 };
        if (simcore_get_region(world, i, &r) != SIMCORE_OK) continue;
        fprintf(f,
                "    {\"id\": %u, \"col\": %d, \"row\": %d, "
                "\"terrain\": %d, \"faction\": %d, \"population\": %u, "
                "\"garrison\": %u, \"claimCost\": %d}",
                r.id, r.col, r.row, r.terrain, r.faction,
                r.population, r.garrison, r.claim_cost);
        if (i + 1 < regions) fputc(',', f);
        fputc('\n', f);
    }
    fputs("  ],\n  \"knowledge\": {\n    \"pools\": [", f);
    for (int i = 0; i < SIMCORE_DOMAIN_COUNT; ++i) {
        fprintf(f, "%s%lld", i ? ", " : "", (long long)knowledge.pools[i]);
    }
    fputs("],\n    \"skill\": [", f);
    for (int i = 0; i < SIMCORE_DOMAIN_COUNT; ++i) {
        fprintf(f, "%s%d", i ? ", " : "", knowledge.skill[i]);
    }
    fprintf(f, "],\n    \"candidates\": %u,\n    \"known\": %u\n  },\n",
            knowledge.candidates, knowledge.known);
    fprintf(f,
            "  \"provisions\": {\"level\": %d, \"missingMilli\": %lld, "
            "\"citizens\": %u, \"deaths\": %u, \"arrivals\": %u},\n",
            provisions.level, (long long)provisions.missing_milli,
            provisions.citizens, provisions.deaths, provisions.arrivals);
    fprintf(f,
            "  \"status\": {\"status\": %d, \"faction\": %d, \"gameOver\": %d},\n",
            status.status, status.faction, status.game_over);
    fprintf(f,
            "  \"pressure\": {\"expansion\": %d, \"stagnation\": %d, "
            "\"claims\": %d, \"threat\": %d, \"defense\": %d},\n",
            pressure.expansion_level, pressure.stagnation_level,
            pressure.claims, pressure.threat, pressure.defense);
    fprintf(f,
            "  \"threat\": {\"active\": %d, \"state\": %d, \"wave\": %d, "
            "\"region\": %d, \"arrivesDay\": %d, \"strength\": %d, "
            "\"archers\": %d}\n",
            threat.active, threat.state, threat.wave, threat.region,
            threat.arrives_day, threat.strength, threat.archers);
    fputs("}\n", f);
    fclose(f);
    return true;
}

bool host_write_state_json(const char *path, const simcore_world_t *world,
                           const char *hash) {
    const host_selection_t none = { HOST_SELECT_NONE, 0 };
    return host_write_state_json_ex(path, world, hash, "S0", NULL, 0, &none);
}
