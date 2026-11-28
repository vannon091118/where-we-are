/* M1-Host: eine echte simcore-Sequenz, gerendert mit raylib.

   Der Host liest ausschliesslich generierte Content-Daten und die Views des
   C11-Kerns. Er fuehrt keine zweite Simulation: Setup, Tick und Hash laufen
   ueber simcore_*; das Bild ist Darstellung, nicht Wahrheit. */
#include "raylib.h"
#include "simcore.h"
#include "generated_content.h"
#include "view.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>

#ifdef _WIN32
#include <direct.h>
#define HOST_MKDIR(path) _mkdir(path)
#else
#define HOST_MKDIR(path) mkdir(path, 0777)
#endif

#define HOST_WIDTH 1280
#define HOST_HEIGHT 720
#define HOST_OUT "docs/09-planning/bilder"
#define HOST_SHOT_START HOST_OUT "/raylib-m1-start.png"
#define HOST_SHOT_END HOST_OUT "/raylib-m1-end.png"
#define HOST_RUN HOST_OUT "/raylib-m1-run.json"

static bool ensure_dir(const char *path) {
    if (DirectoryExists(path)) return true;
    return HOST_MKDIR(path) == 0;
}

static void hash_hex(const uint8_t hash[32], char out[65]) {
    for (int i = 0; i < 32; ++i) snprintf(out + i * 2, 3, "%02x", hash[i]);
    out[64] = 0;
}

static void fail(const char *message) {
    fprintf(stderr, "BLOCK: %s\n", message);
}

static simcore_world_t *build_world(void) {
    simcore_world_t *world = NULL;
    if (simcore_create(&world) != SIMCORE_OK) return NULL;
    simcore_config_t config = {
        HOST_SEED, HOST_TICK_MINUTES, HOST_TICKS_PER_DAY,
        HOST_FOOD_PER_DAY_MILLI, HOST_FOOD_RESOURCE, HOST_RATION_MILLI,
        HOST_HUNGER_PER_DAY, HOST_REST_PER_DAY, HOST_EAT_THRESHOLD,
        HOST_REST_THRESHOLD
    };
    if (simcore_init(world, &config) != SIMCORE_OK) {
        fail("simcore_init");
        simcore_destroy(world);
        return NULL;
    }
    for (size_t i = 0; i < HOST_RECIPE_COUNT; ++i) {
        const host_recipe_def_t *r = &HOST_RECIPES[i];
        simcore_recipe_t recipe = {
            r->id, r->site_type, r->tool, r->input, r->input_amount,
            r->output, r->output_amount, r->domain, r->requires
        };
        if (simcore_define_recipe(world, &recipe) != SIMCORE_OK) {
            fail("simcore_define_recipe");
            simcore_destroy(world);
            return NULL;
        }
    }
    for (size_t i = 0; i < HOST_DISCOVERY_COUNT; ++i) {
        const host_discovery_def_t *d = &HOST_DISCOVERIES[i];
        simcore_discovery_t discovery = {
            d->id, d->domain, d->threshold, d->half_saturation,
            d->requires, d->input, d->input_amount
        };
        if (simcore_define_discovery(world, &discovery) != SIMCORE_OK) {
            fail("simcore_define_discovery");
            simcore_destroy(world);
            return NULL;
        }
    }
    for (size_t i = 0; i < HOST_SITE_COUNT; ++i) {
        const host_site_def_t *s = &HOST_SITES[i];
        simcore_command_t_payload create = {
            SIMCORE_CMD_CREATE_SITE, s->id, s->type, s->x, s->y
        };
        if (simcore_dispatch(world, &create) != SIMCORE_OK) {
            fail("simcore_dispatch create site");
            simcore_destroy(world);
            return NULL;
        }
        for (uint32_t j = 0; j < s->lot_count; ++j) {
            const host_lot_def_t *lot = &HOST_LOTS[s->lot_start + j];
            simcore_command_t_payload add = {
                SIMCORE_CMD_ADD_LOT, lot->site, lot->resource, lot->amount, 0
            };
            if (simcore_dispatch(world, &add) != SIMCORE_OK) {
                fail("simcore_dispatch add lot");
                simcore_destroy(world);
                return NULL;
            }
        }
        for (uint32_t j = 0; j < s->yield_count; ++j) {
            const host_yield_def_t *yield = &HOST_YIELDS[s->yield_start + j];
            simcore_command_t_payload set = {
                SIMCORE_CMD_SET_SITE_YIELD, yield->site, yield->resource,
                yield->amount, yield->cap
            };
            if (simcore_dispatch(world, &set) != SIMCORE_OK) {
                fail("simcore_dispatch yield");
                simcore_destroy(world);
                return NULL;
            }
        }
    }
    for (size_t i = 0; i < HOST_CITIZEN_COUNT; ++i) {
        const host_citizen_def_t *c = &HOST_CITIZENS[i];
        simcore_command_t_payload citizen = {
            SIMCORE_CMD_CREATE_CITIZEN, c->id, c->hunger, c->rest, 0
        };
        if (simcore_dispatch(world, &citizen) != SIMCORE_OK) {
            fail("simcore_dispatch citizen");
            simcore_destroy(world);
            return NULL;
        }
    }
    simcore_command_t_payload work = {
        SIMCORE_CMD_ASSIGN_WORK, HOST_WORK_CITIZEN, HOST_TREE_SITE, 0, 0
    };
    if (simcore_dispatch(world, &work) != SIMCORE_OK) {
        fail("simcore_dispatch work");
        simcore_destroy(world);
        return NULL;
    }
    return world;
}

static void write_run_json(const simcore_world_t *world, const char *start_hash,
                           const char *end_hash, int64_t food_start,
                           int64_t branch_start, uint32_t citizens_start) {
    int64_t end_tick = 0;
    int64_t end_day = 0;
    simcore_get_tick(world, &end_tick);
    simcore_get_day(world, &end_day);
    int64_t food_end = host_total_amount(world, HOST_FOOD_RESOURCE);
    int64_t branch_end = host_total_amount(world, HOST_BRANCH_RESOURCE);
    simcore_status_view_t status = { 0 };
    simcore_get_status(world, &status);
    FILE *f = fopen(HOST_RUN, "wb");
    if (!f) {
        fail("run.json nicht schreibbar");
        return;
    }
    fprintf(f,
            "{\n"
            "  \"sequence\": \"M1.2\",\n"
            "  \"seed\": %llu,\n"
            "  \"ticks\": %d,\n"
            "  \"startTick\": 0,\n"
            "  \"endTick\": %lld,\n"
            "  \"startDay\": 0,\n"
            "  \"endDay\": %lld,\n"
            "  \"citizens\": %u,\n"
            "  \"siteCount\": %u,\n"
            "  \"foodStart\": %lld,\n"
            "  \"foodEnd\": %lld,\n"
            "  \"branchStart\": %lld,\n"
            "  \"branchEnd\": %lld,\n"
            "  \"gameOver\": %d,\n"
            "  \"startHash\": \"%s\",\n"
            "  \"endHash\": \"%s\",\n"
            "  \"sequenceFile\": \"%s\",\n"
            "  \"screenshotStart\": \"%s\",\n"
            "  \"screenshotEnd\": \"%s\",\n"
            "  \"window\": \"%dx%d\",\n"
            "  \"ui\": \"fixed panels; labels ASCII; no overlap\"\n"
            "}\n",
            (unsigned long long)HOST_SEED, HOST_TICKS, (long long)end_tick,
            (long long)end_day, citizens_start, (unsigned)HOST_SITE_COUNT,
            (long long)food_start, (long long)food_end, (long long)branch_start,
            (long long)branch_end, status.game_over, start_hash, end_hash,
            "host/m1_commands.txt", HOST_SHOT_START, HOST_SHOT_END,
            HOST_WIDTH, HOST_HEIGHT);
    fclose(f);
}

int main(void) {
    if (!ensure_dir("docs") || !ensure_dir("docs/09-planning")
        || !ensure_dir(HOST_OUT)) {
        fail("Ausgabeverzeichnis");
        return 1;
    }
    simcore_world_t *world = build_world();
    if (!world) return 1;

    int64_t food_start = host_total_amount(world, HOST_FOOD_RESOURCE);
    int64_t branch_start = host_total_amount(world, HOST_BRANCH_RESOURCE);
    uint32_t citizens_start = 0;
    simcore_get_citizen_count(world, &citizens_start);
    uint8_t start_raw[32];
    if (simcore_get_hash(world, start_raw) != SIMCORE_OK) {
        fail("start hash");
        simcore_destroy(world);
        return 1;
    }
    char start_hash[65];
    char end_hash[65] = { 0 };
    hash_hex(start_raw, start_hash);

    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(HOST_WIDTH, HOST_HEIGHT, "Where We Are - M1 Host");
    if (!IsWindowReady()) {
        fail("Fenster");
        simcore_destroy(world);
        return 1;
    }
    SetTargetFPS(60);
    for (int frame = 0; frame < 3; ++frame) {
        BeginDrawing();
        host_draw_scene(world, 0, start_hash, end_hash);
        EndDrawing();
    }
    if (!host_export_png(HOST_SHOT_START)) {
        fail("Start-PNG");
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }

    int ticks_done = 0;
    double accumulator = 0.0;
    int hold = 0;
    while (!WindowShouldClose()) {
        if (ticks_done < HOST_TICKS) {
            accumulator += GetFrameTime() * 30.0; /* 3x: 30 Ticks je Sekunde */
            while (accumulator >= 1.0 && ticks_done < HOST_TICKS) {
                if (simcore_tick(world, 1) != SIMCORE_OK) {
                    fail("simcore_tick");
                    CloseWindow();
                    simcore_destroy(world);
                    return 1;
                }
                ticks_done++;
                accumulator -= 1.0;
            }
        }
        BeginDrawing();
        host_draw_scene(world, ticks_done, start_hash, end_hash);
        EndDrawing();
        if (ticks_done >= HOST_TICKS && ++hold > 20) break;
    }
    if (ticks_done < HOST_TICKS) {
        fail("Fenster vor Sequenzende geschlossen");
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }

    uint8_t end_raw[32];
    if (simcore_get_hash(world, end_raw) != SIMCORE_OK) {
        fail("end hash");
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    hash_hex(end_raw, end_hash);
    for (int frame = 0; frame < 3; ++frame) {
        BeginDrawing();
        host_draw_scene(world, HOST_TICKS, start_hash, end_hash);
        EndDrawing();
    }
    if (!host_export_png(HOST_SHOT_END)) {
        fail("End-PNG");
        CloseWindow();
        simcore_destroy(world);
        return 1;
    }
    write_run_json(world, start_hash, end_hash, food_start, branch_start,
                   citizens_start);
    printf("M1 startHash=%s\nM1 endHash=%s\nM1 food=%lld branch=%lld\n",
           start_hash, end_hash,
           (long long)host_total_amount(world, HOST_FOOD_RESOURCE),
           (long long)host_total_amount(world, HOST_BRANCH_RESOURCE));
    CloseWindow();
    simcore_destroy(world);
    return 0;
}
