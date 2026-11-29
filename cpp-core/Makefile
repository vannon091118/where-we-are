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
TEST_SRC := $(TEST_DIR)/test_simcore.c $(TEST_DIR)/test_needs.c $(TEST_DIR)/test_world.c \
	$(TEST_DIR)/test_build.c $(TEST_DIR)/test_population.c \
	$(TEST_DIR)/test_work.c $(TEST_DIR)/test_select.c $(TEST_DIR)/test_recipe.c \
	$(TEST_DIR)/test_store.c $(TEST_DIR)/test_perf.c $(TEST_DIR)/test_projectile.c $(TEST_DIR)/test_migration.c $(TEST_DIR)/test_pressure.c $(TEST_DIR)/test_knowledge.c $(TEST_DIR)/test_skill.c $(TEST_DIR)/test_raid.c
LIB := $(BUILD_DIR)/libsimcore.so
STATIC := $(BUILD_DIR)/libsimcore.a
CLI := $(BUILD_DIR)/simcore_cli
CLI_SRC := acceptance/simcore_cli.c acceptance/state_json.c acceptance/state_json_rooms.c
BENCH := $(BUILD_DIR)/bench_tick
BENCH_SRC := bench/bench_tick.c
.PHONY: all clean test run bench
all: $(TEST) $(LIB) $(STATIC) $(CLI) $(BENCH)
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
test: $(TEST)
	@./$(TEST)$(EXE)
run: test
clean:
	@rm -rf $(BUILD_DIR)
