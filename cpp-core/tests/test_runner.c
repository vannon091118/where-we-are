/* Testatom-Runner: führt eine oder mehrere Gruppen aus und schreibt JUnit-XML. */
#include "test_harness.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

typedef struct {
    const char *name;
    void (*run)(void);
} test_suite_t;

static void run_core_group(void) { (void)run_core_tests(); }

static const test_suite_t suites[] = {
    { "core", run_core_group },
    { "sha256", run_sha256_tests },
    { "needs", run_needs_tests },
    { "world", run_world_tests },
    { "build", run_build_tests },
    { "population", run_population_tests },
    { "work", run_work_tests },
    { "select", run_select_tests },
    { "recipe", run_recipe_tests },
    { "store", run_store_tests },
    { "perf", run_perf_tests },
    { "projectile", run_projectile_tests },
    { "migration", run_migration_tests },
    { "pressure", run_pressure_tests },
    { "knowledge", run_knowledge_tests },
    { "skill", run_skill_tests },
    { "raid", run_raid_tests },
    { "npc", run_npc_tests },
    { "longterm", run_longterm_tests },
    { "world_start", run_world_start_tests },
    { "new_world", run_new_world_tests },
    { "world_save", run_world_save_tests },
    { "world_save_legacy", run_world_save_legacy_tests },
    { "longterm_world", run_longterm_world_tests },
    { "walk", run_walk_tests },
    { "agent", run_agent_tests },
    { "wear", run_wear_tests },
    { "transport", run_transport_tests },
    { "field", run_field_tests },
    { "aridity", run_aridity_tests },
};

#define SUITE_COUNT ((int)(sizeof(suites) / sizeof(suites[0])))

static double now_seconds(void) {
    return (double)clock() / (double)CLOCKS_PER_SEC;
}

static void xml_escape(FILE *out, const char *text) {
    for (const char *cursor = text; *cursor != '\0'; ++cursor) {
        switch (*cursor) {
        case '&': fputs("&amp;", out); break;
        case '<': fputs("&lt;", out); break;
        case '>': fputs("&gt;", out); break;
        case '"': fputs("&quot;", out); break;
        case '\'': fputs("&apos;", out); break;
        default: fputc(*cursor, out); break;
        }
    }
}

static int write_junit(const char *path, const int *selected,
                       const int *failures, const double *seconds) {
    FILE *out = fopen(path, "w");
    if (!out) {
        fprintf(stderr, "JUnit-Datei nicht schreibbar: %s\n", path);
        return 0;
    }

    int tests = 0;
    int failed = 0;
    double total = 0.0;
    for (int index = 0; index < SUITE_COUNT; ++index) {
        if (selected[index]) {
            tests++;
            failed += failures[index] != 0;
            total += seconds[index];
        }
    }

    fputs("<?xml version=\"1.0\" encoding=\"UTF-8\"?>\n", out);
    fprintf(out, "<testsuites tests=\"%d\" failures=\"%d\">\n", tests, failed);
    fprintf(out, "  <testsuite name=\"simcore\" tests=\"%d\" failures=\"%d\" time=\"%.3f\">\n",
            tests, failed, total);
    for (int index = 0; index < SUITE_COUNT; ++index) {
        if (!selected[index]) continue;
        fputs("    <testcase classname=\"simcore\" name=\"", out);
        xml_escape(out, suites[index].name);
        fprintf(out, "\" time=\"%.3f\">", seconds[index]);
        if (failures[index]) {
            fprintf(out, "<failure message=\"%d Prüfungen fehlgeschlagen\"/>", failures[index]);
        }
        fputs("</testcase>\n", out);
    }
    fputs("  </testsuite>\n</testsuites>\n", out);
    return fclose(out) == 0;
}

int main(int argc, char **argv) {
    const char *atoms = NULL;
    const char *junit_path = NULL;

    for (int index = 1; index < argc; ++index) {
        if (strcmp(argv[index], "--atoms") == 0 && index + 1 < argc) {
            atoms = argv[++index];
        } else if (strcmp(argv[index], "--junit") == 0 && index + 1 < argc) {
            junit_path = argv[++index];
        } else {
            fprintf(stderr, "Unbekanntes Argument: %s\n", argv[index]);
            fprintf(stderr, "Aufruf: %s [--atoms \"core needs ...\"] [--junit PFAD]\n", argv[0]);
            return 2;
        }
    }

    int selected[SUITE_COUNT] = { 0 };
    int any_selected = 0;
    if (atoms && atoms[0] != '\0') {
        char buffer[2048];
        snprintf(buffer, sizeof(buffer), "%s", atoms);
        for (char *token = strtok(buffer, " \t\n"); token != NULL;
             token = strtok(NULL, " \t\n")) {
            int found = 0;
            for (int index = 0; index < SUITE_COUNT; ++index) {
                if (strcmp(token, suites[index].name) == 0) {
                    selected[index] = 1;
                    any_selected = 1;
                    found = 1;
                    break;
                }
            }
            if (!found) {
                fprintf(stderr, "Unbekanntes Testatom: %s\n", token);
                return 2;
            }
        }
    }
    if (!any_selected) {
        for (int index = 0; index < SUITE_COUNT; ++index) {
            selected[index] = 1;
        }
    }

    int failures[SUITE_COUNT] = { 0 };
    double seconds[SUITE_COUNT] = { 0.0 };
    int total_passed = 0;
    int total_failed = 0;

    for (int index = 0; index < SUITE_COUNT; ++index) {
        if (!selected[index]) continue;
        tests_passed = 0;
        tests_failed = 0;
        double start = now_seconds();
        suites[index].run();
        seconds[index] = now_seconds() - start;
        failures[index] = tests_failed;
        total_passed += tests_passed;
        total_failed += tests_failed;
        printf("Gruppe %s: %d passed, %d failed (%.3fs)\n",
               suites[index].name, tests_passed, tests_failed, seconds[index]);
    }

    printf("\nResult: %d passed, %d failed\n", total_passed, total_failed);
    if (junit_path && !write_junit(junit_path, selected, failures, seconds)) {
        return 1;
    }
    return total_failed ? 1 : 0;
}
