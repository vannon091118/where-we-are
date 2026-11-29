"""Bäckt content/animations/ als Clip-Registry in den Host-Header."""
from __future__ import annotations

import json
from pathlib import Path


def load_clips(root: Path) -> list[dict]:
    directory = root / "content" / "animations"
    manifest = json.loads((directory / "manifest.json").read_text(encoding="utf-8"))
    return [json.loads((directory / entry["file"]).read_text(encoding="utf-8"))
            for entry in manifest.get("clips", [])]


def emit_clips(add, c_string, clips: list[dict]) -> None:
    add("typedef struct {")
    add("    const char *id;")
    add("    const char *action;")
    add("    const char *direction;")
    add("    const char *asset;")
    add("    int frame_count;")
    add("    int frame_indices[HOST_CLIP_FRAMES];")
    add("    int durations_ms[HOST_CLIP_FRAMES];")
    add("    int anchor_x;")
    add("    int anchor_y;")
    add("    bool loop;")
    add("    int equipment_count;")
    add("    const char *equipment[8];")
    add("} host_clip_def_t;")
    add("")
    add("static const host_clip_def_t HOST_CLIPS[] = {")
    for clip in clips:
        indices = ", ".join(str(int(v)) for v in clip["frame_indices"])
        durations = ", ".join(str(int(v)) for v in clip["durations_ms"])
        equipment = ", ".join(c_string(item) for item in clip.get("equipment", []))
        add(f'    {{ {c_string(clip["id"])}, {c_string(clip["action"])}, '
            f'{c_string(clip["direction"])}, {c_string(clip["asset"])}, '
            f'{int(clip["frame_count"])}, {{ {indices} }}, {{ {durations} }}, '
            f'{int(clip["anchor_x"])}, {int(clip["anchor_y"])}, '
            f'{"true" if clip.get("loop") else "false"}, '
            f'{int(clip.get("equipment_count", len(clip.get("equipment", []))))}, '
            f'{{ {equipment} }} }},')
    add("};")
    add("#define HOST_CLIP_COUNT (sizeof(HOST_CLIPS) / sizeof(HOST_CLIPS[0]))")
    add("")
