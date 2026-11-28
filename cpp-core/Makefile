# SimCore Makefile – Host-Build (Linux/Android aarch64) für TDD-Tests.
# Keine CMake-Abhaengigkeit, funktioniert mit plain make + clang.

CC      := clang
CFLAGS  := -Wall -Wextra -Werror -std=c11 -O2 -g -I include
LDFLAGS :=

SRC_DIR  := src
INC_DIR  := include
TEST_DIR := tests
BUILD_DIR := build

SRCS   := $(wildcard $(SRC_DIR)/*.c)
OBJS   := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
TEST   := $(BUILD_DIR)/test_simcore
TEST_SRC := $(TEST_DIR)/test_simcore.c
SHARED_LIB := $(BUILD_DIR)/libsimcore.so

.PHONY: all clean test run

all: $(TEST) $(SHARED_LIB)

$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)

$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(TEST): $(TEST_SRC) $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(TEST_SRC) $(OBJS) -o $@ $(LDFLAGS)

$(SHARED_LIB): $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) -shared -fPIC $(SRC_DIR)/determinism.c $(SRC_DIR)/world.c -o $@ $(LDFLAGS)

test: $(TEST)
	@echo "=== Ausfuehre SimCore Tests ==="
	@./$(TEST)

run: test

clean:
	@rm -rf $(BUILD_DIR)
