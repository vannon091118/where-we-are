#!/usr/bin/env python3
"""
SimCore TDD-Test ueber Python ctypes.
Lädt die echte C-Shared-Library und testet die ABI-Schnittstelle,
die später von Defold/Lua verwendet wird.
"""
import ctypes
import os
import sys

LIB_PATH = os.path.join(os.path.dirname(__file__), "..", "build", "libsimcore.so")

# --- C-Typen spiegeln simcore.h wider ---

class simcore_command_t_payload(ctypes.Structure):
    _fields_ = [
        ("cmd", ctypes.c_int),
        ("arg1", ctypes.c_int64),
        ("arg2", ctypes.c_int64),
        ("arg3", ctypes.c_int64),
    ]

class simcore_config_t(ctypes.Structure):
    _fields_ = [
        ("seed", ctypes.c_uint64),
        ("tick_length", ctypes.c_int32),
    ]

# --- Library laden ---

lib = ctypes.CDLL(LIB_PATH)

# Funktionssignaturen
lib.simcore_create.argtypes = [ctypes.POINTER(ctypes.c_void_p)]
lib.simcore_create.restype = ctypes.c_int

lib.simcore_destroy.argtypes = [ctypes.c_void_p]
lib.simcore_destroy.restype = ctypes.c_int

lib.simcore_init.argtypes = [ctypes.c_void_p, ctypes.POINTER(simcore_config_t)]
lib.simcore_init.restype = ctypes.c_int

lib.simcore_dispatch.argtypes = [ctypes.c_void_p, ctypes.POINTER(simcore_command_t_payload)]
lib.simcore_dispatch.restype = ctypes.c_int

lib.simcore_tick.argtypes = [ctypes.c_void_p, ctypes.c_int32]
lib.simcore_tick.restype = ctypes.c_int

lib.simcore_get_tick.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_int64)]
lib.simcore_get_tick.restype = ctypes.c_int

lib.simcore_get_resource.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.POINTER(ctypes.c_int64)]
lib.simcore_get_resource.restype = ctypes.c_int

lib.simcore_get_hash.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint8)]
lib.simcore_get_hash.restype = ctypes.c_int

lib.simcore_save_size.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_size_t)]
lib.simcore_save_size.restype = ctypes.c_int

lib.simcore_save.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t]
lib.simcore_save.restype = ctypes.c_int

lib.simcore_load.argtypes = [ctypes.c_void_p, ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t]
lib.simcore_load.restype = ctypes.c_int

lib.simcore_sha256.argtypes = [ctypes.POINTER(ctypes.c_uint8), ctypes.c_size_t, ctypes.POINTER(ctypes.c_uint8)]
lib.simcore_sha256.restype = ctypes.c_int

lib.simcore_fixed_from_int.argtypes = [ctypes.c_int64]
lib.simcore_fixed_from_int.restype = ctypes.c_int64

lib.simcore_fixed_mul.argtypes = [ctypes.c_int64, ctypes.c_int64]
lib.simcore_fixed_mul.restype = ctypes.c_int64

lib.simcore_fixed_to_int.argtypes = [ctypes.c_int64]
lib.simcore_fixed_to_int.restype = ctypes.c_int64

# Konstanten
SIMCORE_OK = 0
SIMCORE_ERR_INVALID_ARG = -1
SIMCORE_ERR_NOT_INITIALIZED = -3
SIMCORE_ERR_ALREADY_INITIALIZED = -4
SIMCORE_ERR_SAVE_CORRUPT = -5

SIMCORE_CMD_INIT_WORLD = 0
SIMCORE_CMD_ADD_RESOURCE = 1
SIMCORE_CMD_CONSUME_RESOURCE = 2
SIMCORE_CMD_TICK = 3
SIMCORE_CMD_SET_SEED = 4

SIMCORE_RES_WOOD = 0
SIMCORE_RES_STONE = 1
SIMCORE_RES_FOOD = 2
SIMCORE_RES_COUNT = 3

# --- Test-Helfer ---

tests_run = 0
tests_passed = 0
tests_failed = 0

def test(name):
    global tests_run
    tests_run += 1
    print(f"  TEST: {name} ... ", end="", flush=True)

def pass_test():
    global tests_passed
    tests_passed += 1
    print("PASS")

def fail(msg):
    global tests_failed
    tests_failed += 1
    print(f"FAIL: {msg}")

def assert_eq(actual, expected, msg):
    if actual != expected:
        fail(f"{msg}: expected {expected}, got {actual}")
        return False
    return True

def assert_true(cond, msg):
    if not cond:
        fail(msg)
        return False
    return True

# --- Tests ---

def test_create_destroy():
    test("simcore_create/destroy")
    world_ptr = ctypes.c_void_p()
    r = lib.simcore_create(ctypes.byref(world_ptr))
    assert_eq(r, SIMCORE_OK, "create returned non-OK")
    assert_true(world_ptr.value != 0, "create returned NULL pointer")
    r = lib.simcore_destroy(world_ptr)
    assert_eq(r, SIMCORE_OK, "destroy returned non-OK")
    pass_test()

def test_init():
    test("simcore_init with seed")
    world_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(world_ptr))
    cfg = simcore_config_t(seed=12345, tick_length=10)
    r = lib.simcore_init(world_ptr, ctypes.byref(cfg))
    assert_eq(r, SIMCORE_OK, "init returned non-OK")
    tick = ctypes.c_int64(-1)
    r = lib.simcore_get_tick(world_ptr, ctypes.byref(tick))
    assert_eq(r, SIMCORE_OK, "get_tick returned non-OK")
    assert_eq(tick.value, 0, "tick should be 0 after init")
    lib.simcore_destroy(world_ptr)
    pass_test()

def test_add_resource():
    test("simcore_dispatch ADD_RESOURCE")
    world_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(world_ptr))
    cfg = simcore_config_t(seed=1, tick_length=10)
    lib.simcore_init(world_ptr, ctypes.byref(cfg))

    cmd = simcore_command_t_payload(cmd=SIMCORE_CMD_ADD_RESOURCE, arg1=SIMCORE_RES_WOOD, arg2=100, arg3=0)
    r = lib.simcore_dispatch(world_ptr, ctypes.byref(cmd))
    assert_eq(r, SIMCORE_OK, "add resource returned non-OK")

    wood = ctypes.c_int64(-1)
    r = lib.simcore_get_resource(world_ptr, SIMCORE_RES_WOOD, ctypes.byref(wood))
    assert_eq(r, SIMCORE_OK, "get_resource returned non-OK")
    assert_eq(wood.value, 100, "wood should be 100")

    lib.simcore_destroy(world_ptr)
    pass_test()

def test_consume_resource():
    test("simcore_dispatch CONSUME_RESOURCE")
    world_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(world_ptr))
    cfg = simcore_config_t(seed=1, tick_length=10)
    lib.simcore_init(world_ptr, ctypes.byref(cfg))

    add = simcore_command_t_payload(cmd=SIMCORE_CMD_ADD_RESOURCE, arg1=SIMCORE_RES_WOOD, arg2=50, arg3=0)
    lib.simcore_dispatch(world_ptr, ctypes.byref(add))

    cons = simcore_command_t_payload(cmd=SIMCORE_CMD_CONSUME_RESOURCE, arg1=SIMCORE_RES_WOOD, arg2=20, arg3=0)
    r = lib.simcore_dispatch(world_ptr, ctypes.byref(cons))
    assert_eq(r, SIMCORE_OK, "consume returned non-OK")

    wood = ctypes.c_int64(-1)
    lib.simcore_get_resource(world_ptr, SIMCORE_RES_WOOD, ctypes.byref(wood))
    assert_eq(wood.value, 30, "wood should be 30 after consuming 20 of 50")

    # Nicht genug Ressourcen
    cons2 = simcore_command_t_payload(cmd=SIMCORE_CMD_CONSUME_RESOURCE, arg1=SIMCORE_RES_WOOD, arg2=100, arg3=0)
    r = lib.simcore_dispatch(world_ptr, ctypes.byref(cons2))
    assert_eq(r, SIMCORE_ERR_INVALID_ARG, "consume more than available should fail")

    lib.simcore_destroy(world_ptr)
    pass_test()

def test_tick():
    test("simcore_tick advances tick and consumes food")
    world_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(world_ptr))
    cfg = simcore_config_t(seed=1, tick_length=10)
    lib.simcore_init(world_ptr, ctypes.byref(cfg))

    add_food = simcore_command_t_payload(cmd=SIMCORE_CMD_ADD_RESOURCE, arg1=SIMCORE_RES_FOOD, arg2=100, arg3=0)
    lib.simcore_dispatch(world_ptr, ctypes.byref(add_food))

    r = lib.simcore_tick(world_ptr, 10)
    assert_eq(r, SIMCORE_OK, "tick returned non-OK")

    tick = ctypes.c_int64(0)
    lib.simcore_get_tick(world_ptr, ctypes.byref(tick))
    assert_eq(tick.value, 10, "tick should be 10 after 10 ticks")

    food = ctypes.c_int64(0)
    lib.simcore_get_resource(world_ptr, SIMCORE_RES_FOOD, ctypes.byref(food))
    assert_eq(food.value, 90, "food should be 90 after 10 ticks")

    lib.simcore_destroy(world_ptr)
    pass_test()

def test_determinism():
    test("determinism: same seed+commands => same hash on two worlds")
    w1_ptr = ctypes.c_void_p()
    w2_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w1_ptr))
    lib.simcore_create(ctypes.byref(w2_ptr))

    cfg = simcore_config_t(seed=424242, tick_length=10)
    lib.simcore_init(w1_ptr, ctypes.byref(cfg))
    lib.simcore_init(w2_ptr, ctypes.byref(cfg))

    cmds = [
        (SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_WOOD, 100, 0),
        (SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_STONE, 50, 0),
        (SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_FOOD, 200, 0),
        (SIMCORE_CMD_TICK, 10, 0, 0),
        (SIMCORE_CMD_CONSUME_RESOURCE, SIMCORE_RES_FOOD, 5, 0),
        (SIMCORE_CMD_TICK, 5, 0, 0),
    ]
    for c in cmds:
        cmd = simcore_command_t_payload(cmd=c[0], arg1=c[1], arg2=c[2], arg3=c[3])
        lib.simcore_dispatch(w1_ptr, ctypes.byref(cmd))
        cmd2 = simcore_command_t_payload(cmd=c[0], arg1=c[1], arg2=c[2], arg3=c[3])
        lib.simcore_dispatch(w2_ptr, ctypes.byref(cmd2))

    hash1 = (ctypes.c_uint8 * 32)()
    hash2 = (ctypes.c_uint8 * 32)()
    lib.simcore_get_hash(w1_ptr, hash1)
    lib.simcore_get_hash(w2_ptr, hash2)

    h1 = bytes(hash1)
    h2 = bytes(hash2)
    print(f"    world1 hash: {h1.hex()}")
    print(f"    world2 hash: {h2.hex()}")
    assert_eq(h1, h2, "hashes must be identical for same seed+commands")

    lib.simcore_destroy(w1_ptr)
    lib.simcore_destroy(w2_ptr)
    pass_test()

def test_different_seed():
    test("determinism: different seed => different hash")
    w1_ptr = ctypes.c_void_p()
    w2_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w1_ptr))
    lib.simcore_create(ctypes.byref(w2_ptr))

    cfg1 = simcore_config_t(seed=100, tick_length=10)
    cfg2 = simcore_config_t(seed=200, tick_length=10)
    lib.simcore_init(w1_ptr, ctypes.byref(cfg1))
    lib.simcore_init(w2_ptr, ctypes.byref(cfg2))

    cmd = simcore_command_t_payload(cmd=SIMCORE_CMD_ADD_RESOURCE, arg1=SIMCORE_RES_WOOD, arg2=100, arg3=0)
    lib.simcore_dispatch(w1_ptr, ctypes.byref(cmd))
    cmd2 = simcore_command_t_payload(cmd=SIMCORE_CMD_ADD_RESOURCE, arg1=SIMCORE_RES_WOOD, arg2=100, arg3=0)
    lib.simcore_dispatch(w2_ptr, ctypes.byref(cmd2))

    hash1 = (ctypes.c_uint8 * 32)()
    hash2 = (ctypes.c_uint8 * 32)()
    lib.simcore_get_hash(w1_ptr, hash1)
    lib.simcore_get_hash(w2_ptr, hash2)

    h1 = bytes(hash1)
    h2 = bytes(hash2)
    assert_true(h1 != h2, "hashes must differ for different seeds")

    lib.simcore_destroy(w1_ptr)
    lib.simcore_destroy(w2_ptr)
    pass_test()

def test_save_load():
    test("save/load roundtrip: continue after save matches uninterrupted")
    w1_ptr = ctypes.c_void_p()
    w2_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w1_ptr))
    lib.simcore_create(ctypes.byref(w2_ptr))

    cfg = simcore_config_t(seed=777, tick_length=10)
    lib.simcore_init(w1_ptr, ctypes.byref(cfg))
    lib.simcore_init(w2_ptr, ctypes.byref(cfg))

    cmds = [
        (SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_WOOD, 100, 0),
        (SIMCORE_CMD_ADD_RESOURCE, SIMCORE_RES_STONE, 50, 0),
        (SIMCORE_CMD_TICK, 10, 0, 0),
    ]
    for c in cmds:
        cmd = simcore_command_t_payload(cmd=c[0], arg1=c[1], arg2=c[2], arg3=c[3])
        lib.simcore_dispatch(w1_ptr, ctypes.byref(cmd))
        cmd2 = simcore_command_t_payload(cmd=c[0], arg1=c[1], arg2=c[2], arg3=c[3])
        lib.simcore_dispatch(w2_ptr, ctypes.byref(cmd2))

    # w1 speichern
    size = ctypes.c_size_t()
    lib.simcore_save_size(w1_ptr, ctypes.byref(size))
    buffer = (ctypes.c_uint8 * size.value)()
    r = lib.simcore_save(w1_ptr, buffer, size.value)
    assert_eq(r, SIMCORE_OK, "save returned non-OK")

    # w1 weiterspielen
    more = simcore_command_t_payload(cmd=SIMCORE_CMD_TICK, arg1=5, arg2=0, arg3=0)
    lib.simcore_dispatch(w1_ptr, ctypes.byref(more))

    # w2 laden und weiterspielen
    r = lib.simcore_load(w2_ptr, buffer, size.value)
    assert_eq(r, SIMCORE_OK, "load returned non-OK")
    lib.simcore_dispatch(w2_ptr, ctypes.byref(more))

    # Hashes vergleichen
    hash1 = (ctypes.c_uint8 * 32)()
    hash2 = (ctypes.c_uint8 * 32)()
    lib.simcore_get_hash(w1_ptr, hash1)
    lib.simcore_get_hash(w2_ptr, hash2)

    h1 = bytes(hash1)
    h2 = bytes(hash2)
    assert_eq(h1, h2, "save/load roundtrip must produce identical hash")

    lib.simcore_destroy(w1_ptr)
    lib.simcore_destroy(w2_ptr)
    pass_test()

def test_fixed_point():
    test("fixed-point: from_int, mul, to_int roundtrip")
    a = lib.simcore_fixed_from_int(3)
    b = lib.simcore_fixed_from_int(4)
    c = lib.simcore_fixed_mul(a, b)
    result = lib.simcore_fixed_to_int(c)
    assert_eq(result, 12, "3 * 4 should be 12 in fixed-point")

    d = lib.simcore_fixed_mul(lib.simcore_fixed_from_int(2), lib.simcore_fixed_from_int(3))
    r2 = lib.simcore_fixed_to_int(d)
    assert_eq(r2, 6, "2 * 3 should be 6 in fixed-point")
    pass_test()

def test_sha256_null_with_len():
    test("SHA-256: NULL data mit len>0 muss nicht crashen, leeren Hash zurückgeben")
    hash_out = (ctypes.c_uint8 * 32)()
    lib.simcore_sha256(None, 100, hash_out)
    h = bytes(hash_out)
    expected_hex = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
    assert_eq(h.hex(), expected_hex, "SHA-256 NULL+len>0 muss leeren Hash zurückgeben")
    pass_test()

def test_save_load_wrong_size():
    test("save/load: buffer_size != needed muss SAVE_CORRUPT zurückgeben")
    w_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w_ptr))
    cfg = simcore_config_t(seed=1, tick_length=10)
    lib.simcore_init(w_ptr, ctypes.byref(cfg))

    size = ctypes.c_size_t()
    lib.simcore_save_size(w_ptr, ctypes.byref(size))
    buffer = (ctypes.c_uint8 * size.value)()
    lib.simcore_save(w_ptr, buffer, size.value)

    # Zu grosser Buffer
    big_buffer = (ctypes.c_uint8 * (size.value + 10))()
    memcpy_big = big_buffer
    for i in range(size.value):
        memcpy_big[i] = buffer[i]

    w2_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w2_ptr))
    r = lib.simcore_load(w2_ptr, big_buffer, size.value + 10)
    assert_eq(r, SIMCORE_ERR_SAVE_CORRUPT, "load mit zu grossem Buffer muss fehlschlagen")

    # Zu kleiner Buffer
    small_buffer = (ctypes.c_uint8 * (size.value - 1))()
    w3_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w3_ptr))
    r = lib.simcore_load(w3_ptr, small_buffer, size.value - 1)
    assert_eq(r, SIMCORE_ERR_SAVE_CORRUPT, "load mit zu kleinem Buffer muss fehlschlagen")

    lib.simcore_destroy(w_ptr)
    lib.simcore_destroy(w2_ptr)
    lib.simcore_destroy(w3_ptr)
    pass_test()

def test_sha256_null_input():
    test("SHA-256: NULL data with len=0 must not crash, return known hash")
    hash_out = (ctypes.c_uint8 * 32)()
    # data=NULL, len=0 -> soll nicht crashen (kein memcpy von NULL)
    lib.simcore_sha256(None, 0, hash_out)
    h = bytes(hash_out)
    expected_hex = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
    assert_eq(h.hex(), expected_hex, "SHA-256 of NULL+0 must match empty-input known vector")
    pass_test()

def test_save_load_corrupt_magic():
    test("save/load: corrupt magic must return SAVE_CORRUPT")
    w_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w_ptr))
    cfg = simcore_config_t(seed=1, tick_length=10)
    lib.simcore_init(w_ptr, ctypes.byref(cfg))

    size = ctypes.c_size_t()
    lib.simcore_save_size(w_ptr, ctypes.byref(size))
    buffer = (ctypes.c_uint8 * size.value)()
    lib.simcore_save(w_ptr, buffer, size.value)

    # Magic zerstören
    buffer[0] = ord('X')
    buffer[1] = ord('X')
    buffer[2] = ord('X')
    buffer[3] = ord('X')

    w2_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w2_ptr))
    r = lib.simcore_load(w2_ptr, buffer, size.value)
    assert_eq(r, SIMCORE_ERR_SAVE_CORRUPT, "load with corrupt magic must fail")

    lib.simcore_destroy(w_ptr)
    lib.simcore_destroy(w2_ptr)
    pass_test()

def test_save_load_corrupt_version():
    test("save/load: wrong version must return SAVE_CORRUPT")
    w_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w_ptr))
    cfg = simcore_config_t(seed=1, tick_length=10)
    lib.simcore_init(w_ptr, ctypes.byref(cfg))

    size = ctypes.c_size_t()
    lib.simcore_save_size(w_ptr, ctypes.byref(size))
    buffer = (ctypes.c_uint8 * size.value)()
    lib.simcore_save(w_ptr, buffer, size.value)

    # Version zerstören (Byte 4-7)
    buffer[4] = 0xFF
    buffer[5] = 0xFF
    buffer[6] = 0xFF
    buffer[7] = 0xFF

    w2_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w2_ptr))
    r = lib.simcore_load(w2_ptr, buffer, size.value)
    assert_eq(r, SIMCORE_ERR_SAVE_CORRUPT, "load with wrong version must fail")

    lib.simcore_destroy(w_ptr)
    lib.simcore_destroy(w2_ptr)
    pass_test()

def test_save_load_corrupt_checksum():
    test("save/load: corrupt checksum must return SAVE_CORRUPT")
    w_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w_ptr))
    cfg = simcore_config_t(seed=1, tick_length=10)
    lib.simcore_init(w_ptr, ctypes.byref(cfg))

    size = ctypes.c_size_t()
    lib.simcore_save_size(w_ptr, ctypes.byref(size))
    buffer = (ctypes.c_uint8 * size.value)()
    lib.simcore_save(w_ptr, buffer, size.value)

    # Letztes Byte (Prüfsumme) zerstören
    buffer[size.value - 1] = (buffer[size.value - 1] + 1) & 0xFF

    w2_ptr = ctypes.c_void_p()
    lib.simcore_create(ctypes.byref(w2_ptr))
    r = lib.simcore_load(w2_ptr, buffer, size.value)
    assert_eq(r, SIMCORE_ERR_SAVE_CORRUPT, "load with corrupt checksum must fail")

    lib.simcore_destroy(w_ptr)
    lib.simcore_destroy(w2_ptr)
    pass_test()

def test_sha256():
    test("SHA-256: known vector for empty input")
    data = (ctypes.c_uint8 * 0)()
    hash_out = (ctypes.c_uint8 * 32)()
    result = lib.simcore_sha256(data, 0, hash_out)
    assert_eq(result, SIMCORE_OK, "valid SHA-256 input must succeed")
    h = bytes(hash_out)
    expected_hex = "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"
    assert_eq(h.hex(), expected_hex, "SHA-256 of empty input must match known vector")
    assert_eq(lib.simcore_sha256(None, 0, hash_out), SIMCORE_OK,
              "NULL pointer with zero length must hash as empty input")
    assert_eq(lib.simcore_sha256(None, 1, hash_out), SIMCORE_ERR_INVALID_ARG,
              "NULL pointer with nonzero length must be rejected")
    assert_eq(lib.simcore_sha256(data, 0, None), SIMCORE_ERR_INVALID_ARG,
              "NULL output pointer must be rejected")
    pass_test()

# --- Main ---

if __name__ == "__main__":
    print("=== SimCore TDD Tests (via ctypes auf C-Shared-Library) ===\n")
    test_create_destroy()
    test_init()
    test_add_resource()
    test_consume_resource()
    test_tick()
    test_determinism()
    test_different_seed()
    test_save_load()
    test_fixed_point()
    test_sha256_null_input()
    test_sha256_null_with_len()
    test_sha256()
    test_save_load_corrupt_magic()
    test_save_load_corrupt_version()
    test_save_load_corrupt_checksum()
    test_save_load_wrong_size()

    print(f"\n=== Ergebnis: {tests_passed}/{tests_run} Tests bestanden, {tests_failed} fehlgeschlagen ===\n")
    sys.exit(1 if tests_failed > 0 else 0)