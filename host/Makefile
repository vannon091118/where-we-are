# Host baut gegen dieselbe Kernquelle wie Tests und CLI, plus gepinnte Raylib.
CC ?= cc
RAYLIB_DIR ?= ../build/vendor/raylib-5.5
RAYLIB := $(RAYLIB_DIR)/src/libraylib.a
SIMCORE := ../cpp-core/build/libsimcore.a
BUILD_DIR := build
HOST := $(BUILD_DIR)/where-we-are-host
ifeq ($(OS),Windows_NT)
EXE := .exe
LDLIBS := -lopengl32 -lgdi32 -lwinmm
else
EXE :=
LDLIBS := -lGL -lm -lpthread -ldl -lrt -lX11
endif
CFLAGS := -Wall -Wextra -Werror -std=c11 -O2 -fno-fast-math -ffp-contract=off \
	-I $(RAYLIB_DIR)/src -I ../simcore/include
LDFLAGS := $(SIMCORE) $(RAYLIB) $(LDLIBS) -static-libgcc
.PHONY: all clean run
all: $(HOST)$(EXE)
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)
$(HOST)$(EXE): main.c $(RAYLIB) $(SIMCORE) | $(BUILD_DIR)
	$(CC) $(CFLAGS) main.c -o $@ $(LDFLAGS)
run: $(HOST)$(EXE)
	@./$(HOST)$(EXE)
clean:
	@rm -rf $(BUILD_DIR)
