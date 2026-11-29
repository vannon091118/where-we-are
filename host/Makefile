# Host baut gegen dieselbe Kernquelle wie Tests und CLI, plus gepinnte Raylib.
CC ?= cc
PYTHON ?= python
RAYLIB_DIR ?= ../build/vendor/raylib-5.5
RAYLIB := $(RAYLIB_DIR)/src/libraylib.a
SIMCORE := ../cpp-core/build/libsimcore.a
BUILD_DIR := build
HOST := $(BUILD_DIR)/where-we-are-host
CONTENT := generated_content.h
CONTENT_SRC := ../scripts/gen_host_content.py ../preview/server_config.py ../preview/recipes.py \
	../content/kernel.json ../content/resources.json ../content/sites.json \
	../content/site-instances.json ../content/recipes.json ../content/discoveries.json \
	../content/start-state.json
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
.PHONY: all clean run content
all: $(HOST)$(EXE)
content: $(CONTENT)
$(CONTENT): $(CONTENT_SRC)
	$(PYTHON) ../scripts/gen_host_content.py
$(BUILD_DIR):
	@mkdir -p $(BUILD_DIR)
$(HOST)$(EXE): sim_host.c session.c demo.c view.c ui.c ui_inspector.c ui_chrome.c ui_build.c ui_cards.c ui_m34.c font.c ui_dump.c state_dump.c hash.c selection.c actions.c m32.c m32_io.c m33.c m33_io.c m34.c m34_io.c world.c assets.c assets_demo.c map_demo.c camera.c world_view.c world_chunks.c world_demo.c hud.c hud_demo.c view.h session.h demo.h font.h ui_shared.h ui_inspector.h ui_chrome.h ui_build.h ui_dump.h state_dump.h hash.h selection.h actions.h m32.h m32_io.h m33.h m33_io.h ui_m34.h m34.h m34_io.h world.h assets.h assets_demo.h map_demo.h camera.h world_view.h world_chunks.h world_demo.h hud.h hud_demo.h $(CONTENT) $(RAYLIB) $(SIMCORE) | $(BUILD_DIR)
	$(CC) $(CFLAGS) sim_host.c session.c demo.c view.c ui.c ui_inspector.c ui_chrome.c ui_build.c ui_cards.c ui_m34.c font.c ui_dump.c state_dump.c hash.c selection.c actions.c m32.c m32_io.c m33.c m33_io.c m34.c m34_io.c world.c assets.c assets_demo.c map_demo.c camera.c world_view.c world_chunks.c world_demo.c hud.c hud_demo.c -o $@ $(LDFLAGS)
run: $(HOST)$(EXE)
	cd .. && ./host/$(HOST)$(EXE)
clean:
	@rm -rf $(BUILD_DIR)
