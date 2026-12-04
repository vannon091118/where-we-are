# Host baut gegen dieselbe Kernquelle wie Tests und CLI, plus gepinnte Raylib.
CC ?= cc
PYTHON ?= $(shell command -v python3 >/dev/null 2>&1 && echo python3 || echo python)
RAYLIB_DIR ?= ../build/vendor/raylib-5.5
RAYLIB := $(RAYLIB_DIR)/src/libraylib.a
SIMCORE := ../cpp-core/build/libsimcore.a
BUILD_DIR := build
HOST := $(BUILD_DIR)/where-we-are-host
CONTENT := generated_content.h
CONTENT_SRC := ../scripts/gen_host_content.py ../scripts/gen_host_clips.py \
	$(wildcard ../content/animations/*.json) \
	../preview/server_config.py ../preview/recipes.py \
	../content/kernel.json ../content/resources.json ../content/sites.json \
	../content/site-instances.json ../content/recipes.json ../content/discoveries.json \
	../content/start-state.json ../content/strings.json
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
$(HOST)$(EXE): sim_host.c session.c demo.c view.c ui.c ui_inspector.c ui_chrome.c font.c ui_dump.c state_dump.c draw_dump.c hash.c host_input.c ux_keys.c ux_inject.c selection.c m32.c m32_io.c assets.c assets_demo.c map_demo.c camera.c field_geometry.c field_check.c world_projection.c world_evidence.c world_view.c world_entities.c world_actors.c world_chunks.c world_rooms_view.c world_roof_view.c world_hud.c history_panel.c world_demo.c play_flow.c playthrough.c playthrough_evidence.c cpu_player.c longturn.c live_actions.c live_draw.c live_build.c live_panels.c m5_capture.c m5_live.c m51_live.c m52_live.c m6_live.c save_store.c save_menu.c save_check.c hud.c hud_demo.c evidence_time.h view.h session.h demo.h font.h ui_shared.h ui_inspector.h ui_chrome.h ui_dump.h state_dump.h hash.h selection.h m32.h m32_io.h assets.h assets_demo.h map_demo.h camera.h field_geometry.h field_check.h world_projection.h world_evidence.h world_view.h world_entities.h world_actors.h world_chunks.h world_rooms_view.h world_hud.h history_panel.h world_demo.h playthrough_evidence.h live_actions.h live_draw.h live_build.h live_panels.h m5_capture.h m51_live.h m52_live.h m6_live.h save_store.h save_menu.h hud.h hud_demo.h world.c world.h new_world.c new_world.h new_world_frames.c new_world_frames.h $(CONTENT) $(RAYLIB) $(SIMCORE) | $(BUILD_DIR)
	$(CC) $(CFLAGS) sim_host.c session.c demo.c view.c ui.c ui_inspector.c ui_chrome.c font.c ui_dump.c state_dump.c draw_dump.c hash.c host_input.c ux_keys.c ux_inject.c selection.c m32.c m32_io.c assets.c assets_demo.c map_demo.c camera.c field_geometry.c field_check.c world_projection.c world_evidence.c world_view.c world_entities.c world_actors.c world_chunks.c world_rooms_view.c world_roof_view.c world_hud.c history_panel.c world_demo.c play_flow.c playthrough.c playthrough_evidence.c cpu_player.c longturn.c live_actions.c live_draw.c live_build.c live_panels.c m5_capture.c m5_live.c m51_live.c m52_live.c m6_live.c save_store.c save_menu.c save_check.c hud.c hud_demo.c world.c new_world.c new_world_frames.c -o $@ $(LDFLAGS)
run: $(HOST)$(EXE)
	cd .. && ./host/$(HOST)$(EXE)
clean:
	@rm -rf $(BUILD_DIR)
