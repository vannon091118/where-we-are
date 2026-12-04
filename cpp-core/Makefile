# SimCore Host-Tests und Shared Library kompilieren dieselben C-Dateien wie die Defold-Extension.
CC ?= cc
AR ?= ar
ifeq ($(OS),Windows_NT)
EXE := .exe
else
EXE :=
endif
CFLAGS := -Wall -Wextra -Werror -std=c11 -O2 -g -fno-fast-math -ffp-contract=off -fPIC -MMD -MP -I ../simcore/include
LDFLAGS :=
SRC_DIR := ../simcore/src
TEST_DIR := tests
BUILD_DIR := build
SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
TEST := $(BUILD_DIR)/test_simcore
M6_PROBE := $(BUILD_DIR)/m6_probe
M6_PROBE_SRC := acceptance/m6_probe.c
TEST_SRC := $(TEST_DIR)/test_runner.c $(TEST_DIR)/test_simcore.c $(TEST_DIR)/test_needs.c $(TEST_DIR)/test_world.c \
	$(TEST_DIR)/test_build.c $(TEST_DIR)/test_population.c \
	$(TEST_DIR)/test_work.c $(TEST_DIR)/test_select.c $(TEST_DIR)/test_recipe.c \
	$(TEST_DIR)/test_store.c $(TEST_DIR)/test_perf.c $(TEST_DIR)/test_projectile.c $(TEST_DIR)/test_migration.c $(TEST_DIR)/test_pressure.c $(TEST_DIR)/test_knowledge.c $(TEST_DIR)/test_skill.c $(TEST_DIR)/test_raid.c $(TEST_DIR)/test_npc.c 	$(TEST_DIR)/test_longterm.c $(TEST_DIR)/test_longterm_world.c $(TEST_DIR)/test_world_start.c $(TEST_DIR)/test_new_world.c \
	$(TEST_DIR)/test_world_save.c $(TEST_DIR)/test_world_save_legacy.c $(TEST_DIR)/test_walk.c $(TEST_DIR)/test_agent.c $(TEST_DIR)/test_wear.c 	$(TEST_DIR)/test_transport.c $(TEST_DIR)/test_field.c $(TEST_DIR)/test_sha256.c \
	$(TEST_DIR)/test_aridity.c
LIB := $(BUILD_DIR)/libsimcore.so
STATIC := $(BUILD_DIR)/libsimcore.a
CLI := $(BUILD_DIR)/simcore_cli
CLI_SRC := acceptance/simcore_cli.c acceptance/cli_start.c acceptance/cli_new_world.c acceptance/cli_export.c acceptance/state_json.c acceptance/state_json_rooms.c acceptance/state_json_territory.c acceptance/longterm_json.c acceptance/cli_site.c
BENCH := $(BUILD_DIR)/bench_tick
BENCH_SRC := bench/bench_tick.c
NPC_BENCH := $(BUILD_DIR)/bench_npc
NPC_BENCH_SRC := bench/bench_npc.c
HISTORY := $(BUILD_DIR)/history_exhaustion
HISTORY_SRC := bench/history_exhaustion.c
LONGTERM := $(BUILD_DIR)/longterm_bench
LONGTERM_SRC := bench/longterm_bench.c bench/longterm_support.c bench/longterm_regions.c
WAR_SCENARIO := $(BUILD_DIR)/longterm_war_scenario
WAR_SCENARIO_SRC := bench/longterm_war_scenario.c bench/longterm_support.c bench/longterm_regions.c
NEWWORLD_BENCH := $(BUILD_DIR)/newworld_bench
NEWWORLD_BENCH_SRC := bench/newworld_bench.c
.PHONY: all clean test run bench npc-bench history longterm war-scenario newworld-bench m6-probe verify-m6
# `all` baut auch den Headless-Host: golden.py misst damit die Zeichenliste,
# und ein voller Bau muss genau die Menge erzeugen, die das Gate hinterlaesst
# (config/bundle-reste.txt). Ohne ihn waere die Erwartungsliste je nach
# Reihenfolge der Schritte alt.
all: $(TEST) $(LIB) $(STATIC) $(CLI) $(BENCH) $(NPC_BENCH) $(LONGTERM) $(WAR_SCENARIO) $(NEWWORLD_BENCH) $(BUILD_DIR)/host_headless
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

-include $(OBJS:.o=.d)
$(TEST): $(TEST_SRC) $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(TEST_SRC) $(OBJS) -o $@$(EXE) $(LDFLAGS)
$(LIB): $(OBJS) | $(BUILD_DIR)
	$(CC) -shared $(OBJS) -o $@
$(STATIC): $(OBJS) | $(BUILD_DIR)
	$(AR) rcs $@ $(OBJS)
$(CLI): $(CLI_SRC) $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(CLI_SRC) $(OBJS) -o $@$(EXE) $(LDFLAGS)
# Benchmark nutzt den Weltaufbau der Tests, damit Messung und Prüfung dieselbe Last haben.
$(BENCH): $(BENCH_SRC) $(TEST_DIR)/saturated_world.h $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I $(TEST_DIR) $(BENCH_SRC) $(OBJS) -o $@$(EXE) $(LDFLAGS)
bench: $(BENCH)
	@./$(BENCH)$(EXE)
# Vollsimulation der NPC-Arbeitssuche: Bedarf, Tendenz, Balancing, Entscheidungskosten.
$(NPC_BENCH): $(NPC_BENCH_SRC) $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(NPC_BENCH_SRC) $(OBJS) -o $@$(EXE) $(LDFLAGS)
# Reizt die Vorgeschichte über viele Seeds aus und fährt eine Welt bis zum Ende.
$(HISTORY): $(HISTORY_SRC) $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(HISTORY_SRC) $(OBJS) -o $@$(EXE) $(LDFLAGS)
# Langzeit-Welt: Jahre statt Ticks, Module sequenziell, Bericht mit Karte.
$(LONGTERM): $(LONGTERM_SRC) $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(LONGTERM_SRC) $(OBJS) -o $@$(EXE) $(LDFLAGS)
$(WAR_SCENARIO): $(WAR_SCENARIO_SRC) $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(WAR_SCENARIO_SRC) $(OBJS) -o $@$(EXE) $(LDFLAGS)
npc-bench: $(NPC_BENCH)
	@./$(NPC_BENCH)$(EXE)
# Messung des sichtbaren Einstiegs: Lauf bis Jahr 300 und Laden, Median aus Runden.
$(NEWWORLD_BENCH): $(NEWWORLD_BENCH_SRC) $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(NEWWORLD_BENCH_SRC) $(OBJS) -o $@$(EXE) $(LDFLAGS)
newworld-bench: $(NEWWORLD_BENCH)
	@./$(NEWWORLD_BENCH)$(EXE)
history: $(HISTORY)
	@./$(HISTORY)$(EXE)
longterm: $(LONGTERM)
	@./$(LONGTERM)$(EXE)
war-scenario: $(WAR_SCENARIO)
	@./$(WAR_SCENARIO)$(EXE) 16 100000
test: $(TEST)
	@./$(TEST)$(EXE)
$(M6_PROBE): $(M6_PROBE_SRC) $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -I $(TEST_DIR) $(M6_PROBE_SRC) $(OBJS) -o $@$(EXE) $(LDFLAGS)
m6-probe: $(M6_PROBE)
# Ein frischer Checkout führt den M6-Kernblock plus Host-LOD über den Verifier aus.
verify-m6: $(TEST) $(M6_PROBE)
	@python ../scripts/verify_m6.py
# Headless-Host: die echte sim_host.c mit Fassade statt Raylib.
# Der Fensterzweig wird nicht erreicht; --dump-draw kehrt vorher zurueck.
HOST_HEADLESS := $(BUILD_DIR)/host_headless
HEADLESS_OBJS := $(BUILD_DIR)/sim_host_headless.o $(BUILD_DIR)/draw_dump_host.o $(BUILD_DIR)/raylib_stub.o $(BUILD_DIR)/field_check.o $(BUILD_DIR)/field_geometry.o $(BUILD_DIR)/camera.o $(BUILD_DIR)/world_projection.o
HEADLESS_FLAGS := -ffunction-sections -fdata-sections -I ../host -I ../host/headless
$(BUILD_DIR)/sim_host_headless.o: ../host/sim_host.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(HEADLESS_FLAGS) -c $< -o $@
$(BUILD_DIR)/draw_dump_host.o: ../host/draw_dump.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(HEADLESS_FLAGS) -c $< -o $@
$(BUILD_DIR)/raylib_stub.o: ../host/headless/raylib_stub.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(HEADLESS_FLAGS) -c $< -o $@
$(BUILD_DIR)/field_check.o: ../host/field_check.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(HEADLESS_FLAGS) -c $< -o $@
$(BUILD_DIR)/field_geometry.o: ../host/field_geometry.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(HEADLESS_FLAGS) -c $< -o $@
$(BUILD_DIR)/camera.o: ../host/camera.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(HEADLESS_FLAGS) -c $< -o $@
$(BUILD_DIR)/world_projection.o: ../host/world_projection.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(HEADLESS_FLAGS) -c $< -o $@
$(HOST_HEADLESS): $(HEADLESS_OBJS) $(OBJS)
	$(CC) -Wl,--gc-sections -Wl,--unresolved-symbols=ignore-all $(HEADLESS_OBJS) $(OBJS) -o $@$(EXE) $(LDFLAGS)
host-headless: $(HOST_HEADLESS)
	@./$(HOST_HEADLESS)$(EXE) --dump-draw
run: test
clean:
	@rm -rf $(BUILD_DIR)
