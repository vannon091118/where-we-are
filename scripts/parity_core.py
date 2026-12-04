#!/usr/bin/env python3
"""ctypes-Schicht auf libsimcore: wendet einen Vektorschritt an und misst den Zustand."""
from __future__ import annotations

import ctypes
import hashlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIB_NAMES = ("libsimcore.so", "libsimcore.dll", "simcore.dll", "libsimcore.dylib")
CMD_CREATE_SITE = 5
CMD_ADD_LOT = 6
CMD_SET_SITE_YIELD = 9
CMD_CREATE_CITIZEN = 10
CMD_ASSIGN_WORK = 13
CMD_SET_WATCH = 18
CMD_CLAIM_REGION = 11
CMD_RAISE_SITE = 24


class Config(ctypes.Structure):
    _fields_ = [
        ("seed", ctypes.c_uint64),
        ("tick_length", ctypes.c_int32),
        ("ticks_per_day", ctypes.c_int32),
        ("food_per_day_milli", ctypes.c_int64),
        ("food_resource", ctypes.c_int32),
        ("citizen_ration_milli", ctypes.c_int64),
        ("hunger_per_day", ctypes.c_int32),
        ("rest_per_day", ctypes.c_int32),
        ("eat_threshold", ctypes.c_int32),
        ("rest_threshold", ctypes.c_int32),
    ]


class Command(ctypes.Structure):
    _fields_ = [
        ("cmd", ctypes.c_int),
        ("arg1", ctypes.c_int64),
        ("arg2", ctypes.c_int64),
        ("arg3", ctypes.c_int64),
        ("arg4", ctypes.c_int64),
    ]


def load_library() -> ctypes.CDLL:
    for name in LIB_NAMES:
        candidate = ROOT / "cpp-core" / "build" / name
        if candidate.exists():
            return ctypes.CDLL(str(candidate))
    raise SystemExit("BLOCK: Kernbibliothek fehlt; 'make -C cpp-core build/libsimcore.so' ausfuehren")


def describe(library: ctypes.CDLL) -> None:
    library.simcore_create.argtypes = [ctypes.POINTER(ctypes.c_void_p)]
    library.simcore_create.restype = ctypes.c_int
    library.simcore_init.argtypes = [ctypes.c_void_p, ctypes.POINTER(Config)]
    library.simcore_init.restype = ctypes.c_int
    library.simcore_dispatch.argtypes = [ctypes.c_void_p, ctypes.POINTER(Command)]
    library.simcore_dispatch.restype = ctypes.c_int
    library.simcore_tick.argtypes = [ctypes.c_void_p, ctypes.c_int32]
    library.simcore_tick.restype = ctypes.c_int
    library.simcore_get_hash.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint8 * 32)]
    library.simcore_get_hash.restype = ctypes.c_int
    library.simcore_save_size.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_size_t)]
    library.simcore_save_size.restype = ctypes.c_int
    library.simcore_save.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t]
    library.simcore_save.restype = ctypes.c_int
    library.simcore_load.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t]
    library.simcore_load.restype = ctypes.c_int
    library.simcore_get_tick.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_int64)]
    library.simcore_get_tick.restype = ctypes.c_int
    library.simcore_get_day.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_int64)]
    library.simcore_get_day.restype = ctypes.c_int
    library.simcore_destroy.argtypes = [ctypes.c_void_p]
    library.simcore_destroy.restype = ctypes.c_int
    library.simcore_start_world.argtypes = [ctypes.c_void_p, ctypes.POINTER(Config),
                                            ctypes.c_int32, ctypes.c_void_p]
    library.simcore_start_world.restype = ctypes.c_int


def apply_command(library: ctypes.CDLL, world: ctypes.c_void_p, step: dict) -> int:
    operation = step["op"]
    if operation == "tick":
        return library.simcore_tick(world, ctypes.c_int32(step["count"]))
    table = {
        "create": (CMD_CREATE_SITE, "id", "type", "x", "y"),
        "add": (CMD_ADD_LOT, "site", "resource", "amount"),
        "yield": (CMD_SET_SITE_YIELD, "site", "resource", "amount", "cap"),
        "citizen": (CMD_CREATE_CITIZEN, "id", "hunger", "rest"),
        "work": (CMD_ASSIGN_WORK, "person", "site"),
        "watch": (CMD_SET_WATCH, "archers"),
        "claim": (CMD_CLAIM_REGION, "region"),
        "buildsite": (CMD_RAISE_SITE, "site"),
    }
    if operation not in table:
        raise SystemExit(f"BLOCK: unbekannter Vektorschritt {operation}")
    entry = table[operation]
    args = [step.get(key, 0) for key in entry[1:]]
    args += [0] * (4 - len(args))
    payload = Command(entry[0], *args)
    return library.simcore_dispatch(world, ctypes.byref(payload))


def config_struct(config: dict) -> Config:
    return Config(
        config["seed"], config["tickLength"], config["ticksPerDay"], config["foodPerDayMilli"],
        config["foodResource"], config["citizenRationMilli"], config["hungerPerDay"],
        config["restPerDay"], config["eatThreshold"], config["restThreshold"],
    )


def start_hash(config: dict) -> str:
    library = load_library()
    describe(library)
    world = ctypes.c_void_p()
    if library.simcore_create(ctypes.byref(world)) != 0:
        raise SystemExit("BLOCK: simcore_create fehlgeschlagen")
    status = library.simcore_init(world, ctypes.byref(config_struct(config)))
    if status != 0:
        raise SystemExit(f"BLOCK: simcore_init Status {status}")
    value = (ctypes.c_uint8 * 32)()
    if library.simcore_get_hash(world, ctypes.byref(value)) != 0:
        raise SystemExit("BLOCK: simcore_get_hash fehlgeschlagen")
    library.simcore_destroy(world)
    return bytes(value).hex()


def run_vector(config: dict, commands: list[dict]) -> dict:
    library = load_library()
    describe(library)
    world = ctypes.c_void_p()
    if library.simcore_create(ctypes.byref(world)) != 0:
        raise SystemExit("BLOCK: simcore_create fehlgeschlagen")
    structure = config_struct(config)
    status = library.simcore_init(world, ctypes.byref(structure))
    if status != 0:
        raise SystemExit(f"BLOCK: simcore_init Status {status}")
    for index, step in enumerate(commands, 1):
        if step["op"] == "start":
            # Startschritt: neue Welt bei Jahr 0, Jahreslauf bis step["years"].
            # Der Startpfad laeuft im selben Strom wie die uebrigen Schritte.
            library.simcore_destroy(world)
            world = ctypes.c_void_p()
            if library.simcore_create(ctypes.byref(world)) != 0:
                raise SystemExit("BLOCK: simcore_create fehlgeschlagen")
            puffer = ctypes.create_string_buffer(512)
            status = library.simcore_start_world(world, ctypes.byref(structure),
                                                 ctypes.c_int32(step["years"]),
                                                 ctypes.cast(puffer, ctypes.c_void_p))
        else:
            status = apply_command(library, world, step)
        if status != 0:
            raise SystemExit(f"BLOCK: Vektorschritt {index} ({step['op']}) Status {status}")
    core_hash = (ctypes.c_uint8 * 32)()
    if library.simcore_get_hash(world, ctypes.byref(core_hash)) != 0:
        raise SystemExit("BLOCK: simcore_get_hash fehlgeschlagen")
    size = ctypes.c_size_t()
    if library.simcore_save_size(world, ctypes.byref(size)) != 0:
        raise SystemExit("BLOCK: simcore_save_size fehlgeschlagen")
    buffer = (ctypes.c_uint8 * size.value)()
    if library.simcore_save(world, buffer, size) != 0:
        raise SystemExit("BLOCK: simcore_save fehlgeschlagen")
    blob = bytes(buffer)
    tick = ctypes.c_int64()
    day = ctypes.c_int64()
    library.simcore_get_tick(world, ctypes.byref(tick))
    library.simcore_get_day(world, ctypes.byref(day))
    copy = ctypes.c_void_p()
    sanity = 1
    if library.simcore_create(ctypes.byref(copy)) == 0:
        reloaded = (ctypes.c_uint8 * size.value).from_buffer_copy(blob)
        if library.simcore_load(copy, reloaded, size) != 0:
            sanity = 0
        else:
            other = (ctypes.c_uint8 * 32)()
            if library.simcore_get_hash(copy, ctypes.byref(other)) != 0 or bytes(other) != bytes(core_hash):
                sanity = 0
        library.simcore_destroy(copy)
    library.simcore_destroy(world)
    return {
        "coreHash": bytes(core_hash).hex(),
        "tick": tick.value,
        "day": day.value,
        "saveSize": size.value,
        "saveSha256": hashlib.sha256(blob).hexdigest(),
        "saveRoundTrip": sanity,
    }
