# SimCore Host-Tests kompilieren dieselben C-Dateien wie die Defold-Extension.
CC := clang
CFLAGS := -Wall -Wextra -Werror -std=c11 -O2 -g -fno-fast-math -ffp-contract=off -I ../simcore/include
LDFLAGS :=
SRC_DIR := ../simcore/src
TEST_DIR := tests
BUILD_DIR := build
SRCS := $(wildcard $(SRC_DIR)/*.c)
OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD_DIR)/%.o,$(SRCS))
TEST := $(BUILD_DIR)/test_simcore
TEST_SRC := $(TEST_DIR)/test_simcore.c
.PHONY: all clean test run
all: $(TEST)
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)
$(BUILD_DIR)/%.o: $(SRC_DIR)/%.c | $(BUILD_DIR)
	$(CC) $(CFLAGS) -c $< -o $@
$(TEST): $(TEST_SRC) $(OBJS) | $(BUILD_DIR)
	$(CC) $(CFLAGS) $(TEST_SRC) $(OBJS) -o $@ $(LDFLAGS)
test: $(TEST)
	@./$(TEST)
run: test
clean:
	@rm -rf $(BUILD_DIR)
