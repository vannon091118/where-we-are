/* Regressionsschutz für den schnellen Tickpfad.

   Der Tickpfad rechnet den Bedürfniszuwachs nicht mehr als Schleife, sondern
   mit Quotient und Rest aus der Konfiguration. Diese Prüfungen halten fest,
   dass das Ergebnis identisch bleibt: gegen eine Referenzschleife, gegen den
   Hash der gesättigten Welt von vorher und über Save/Load.

   Die Hashwerte sind gegen den Stand mit Todesregel gemessen worden (Benchmark,
   20000 Ticks, Seed 2026, alle 192 Bürger und 32 Stätten). Sie ändern sich nur,
   wenn sich die Simulation selbst ändert — nicht, wenn nur der Tickpfad
   umgebaut wird. Die gesättigte Welt führt seit der Todesregel genug Vorrat
   mit, damit niemand stirbt; vorher lief sie nach fünf Tagen leer. */
#include "test_harness.h"
#include "saturated_world.h"

#define TICKS 20000
#define NEED_TICKS 100

/* Einmalig neu gemessen in Zyklus 28: Save-Version 10 hängt Können und den
   Zähler zum nächsten Punkt an den Wissensblock, damit beides Laden überlebt.
   Damit ändert sich auch der Stand selbst: in der arbeitenden Welt hebt das
   erarbeitete Können die Einheiten je Arbeitstakt (2 + Können/25), die Pools
   wachsen also schneller als zuvor. Die ruhende Welt meldet niemanden zur
   Arbeit an; dort ändert sich nur das Format, nicht die Regel. Beide Werte sind
   gegen denselben Lauf (20000 Ticks, Seed 2026, gesättigte Welt) gemessen.
   Mit Version 12 trägt der Save Anschluss und Tribut; die Hashes sind deshalb
   einmalig neu gemessen. Mit Version 13 trägt der Hash zusätzlich die Feldkarte
   (D-72), mit Feldversion 2 (D-81) wird sie in x periodisch; die Regel bleibt
   gleich; Regionen und Geschichte im Hash; mit der Trockenheit (Save 16) neu gemessen. */
static const char *GOLDEN_WORK =
    "73996b83e2a27159a92bbb38a7e5202428b3f39ec4b8f770f48bc2cc1b4fb724";
static const char *GOLDEN_IDLE =
    "9ac42e924fc3a059fc482d5aede07354a2669b44550ff69176c6fc1839412c5d";

static void hex_of(const uint8_t hash[32], char out[65]) {
    static const char digits[] = "0123456789abcdef";
    for (int index = 0; index < 32; ++index) {
        out[index * 2] = digits[hash[index] >> 4];
        out[index * 2 + 1] = digits[hash[index] & 0x0F];
    }
    out[64] = '\0';
}

/* Referenz: die frühere Schleife, Schritt für Schritt. */
static void reference_needs(int rate, int ticks, int *accum, int *value,
                           int cap, int floor_zero) {
    *accum += rate;
    while (*accum >= ticks) {
        *accum -= ticks;
        if (floor_zero) {
            if (*value > 0) {
                *value -= 1;
            }
        } else if (*value < cap) {
            *value += 1;
        }
    }
}

static int needs_match_reference(int hunger_per_day, int rest_per_day, int ticks_per_day) {
    simcore_world_t *world = NULL;
    simcore_config_t config = {
        99, 10, ticks_per_day, 0, SIMCORE_RES_BERRY, 875,
        hunger_per_day, rest_per_day, 700, 300
    };
    if (simcore_create(&world) != SIMCORE_OK) {
        return 0;
    }
    if (simcore_init(world, &config) != SIMCORE_OK) {
        simcore_destroy(world);
        return 0;
    }
    simcore_command_t_payload create = { SIMCORE_CMD_CREATE_CITIZEN, 1, 120, 900, 0 };
    if (simcore_dispatch(world, &create) != SIMCORE_OK) {
        simcore_destroy(world);
        return 0;
    }
    int ok = tick_to(world, NEED_TICKS);
    simcore_citizen_view_t view = { 0 };
    ok = ok && citizen(world, 0, &view);

    int accum_hunger = 0;
    int accum_rest = 0;
    int hunger = 120;
    int rest = 900;
    for (int step = 0; step < NEED_TICKS; ++step) {
        reference_needs(hunger_per_day, ticks_per_day, &accum_hunger, &hunger, 1000, 0);
        reference_needs(rest_per_day, ticks_per_day, &accum_rest, &rest, 1000, 1);
    }
    ok = ok && view.hunger == hunger && view.rest == rest;
    simcore_destroy(world);
    return ok;
}

void run_perf_tests(void) {
    /* Der Zuwachs je Tick ist exakt derselbe wie in der Referenzschleife —
       auch wenn die Rate nicht in der Tageslänge aufgeht. */
    CHECK("needs: rate below one step per tick",
        needs_match_reference(7, 7, 144));
    CHECK("needs: rate exactly one step per tick",
        needs_match_reference(144, 144, 144));
    CHECK("needs: rate with remainder",
        needs_match_reference(145, 145, 144));
    CHECK("needs: rate of one day per tick",
        needs_match_reference(1000, 400, 1));
    CHECK("needs: rate many steps per tick",
        needs_match_reference(5000, 400, 60));

    /* Gesättigte Welt: derselbe Hash wie vor dem Umbau des Tickpfads. */
    char hex[65];
    simcore_world_t *work = saturated_world(2026, 1);
    int work_ok = work && tick_to(work, TICKS);
    uint8_t hash[32];
    work_ok = work_ok && simcore_get_hash(work, hash) == SIMCORE_OK;
    if (work_ok) {
        hex_of(hash, hex);
        printf("INFO: Arbeitswelt-Hash %s\n", hex);
    }
    CHECK("hash: full load with work is unchanged",
        work_ok && strcmp(hex, GOLDEN_WORK) == 0);


    simcore_world_t *idle = saturated_world(2026, 0);
    int idle_ok = idle && tick_to(idle, TICKS);
    idle_ok = idle_ok && simcore_get_hash(idle, hash) == SIMCORE_OK;
    if (idle_ok) {
        hex_of(hash, hex);
        printf("INFO: Ruhewelt-Hash %s\n", hex);
    }
    CHECK("hash: full load without work is unchanged",
        idle_ok && strcmp(hex, GOLDEN_IDLE) == 0);


    /* Der Cache entsteht bei init und bei load: ein geladener Stand tickt
       genauso weiter wie der ursprüngliche. */
    size_t size = 0;
    uint8_t *buffer = NULL;
    int saved = work && simcore_save_size(work, &size) == SIMCORE_OK && size > 0
        && (buffer = (uint8_t *)malloc(size)) != NULL
        && simcore_save(work, buffer, size) == SIMCORE_OK;
    simcore_world_t *loaded = NULL;
    int loaded_ok = saved && simcore_create(&loaded) == SIMCORE_OK
        && simcore_load(loaded, buffer, size) == SIMCORE_OK;
    int same_after_load = loaded_ok && tick_to(loaded, 500) && tick_to(work, 500)
        && hashes_equal(work, loaded);
    CHECK("needs: a loaded world keeps the same pace", same_after_load);

    free(buffer);
    simcore_destroy(idle);
    simcore_destroy(work);
    simcore_destroy(loaded);
}
