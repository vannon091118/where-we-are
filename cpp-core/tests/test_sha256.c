/* FIPS 180-4: der Kern-Hash ist SHA-256, nicht "32 Byte irgendwas".
   Der Save-Vergleich gegen hashlib hat den little-endian-Laengenfehler gefunden. */
#include "test_harness.h"

static void hex(const uint8_t digest[32], char out[65]) {
    for (int i = 0; i < 32; ++i) {
        snprintf(out + i * 2, 3, "%02x", (unsigned)digest[i]);
    }
    out[64] = '\0';
}

static void pruefe(const char *text, const char *soll) {
    uint8_t summe[32];
    char ist[65];
    const char *wort = text ? text : "";
    int ok = simcore_sha256((const uint8_t *)wort, strlen(wort), summe) == SIMCORE_OK;
    if (!ok) {
        CHECK("sha256: Aufruf", 0);
        return;
    }
    hex(summe, ist);
    printf("  %s -> %s\n", wort[0] ? wort : "(leer)", ist);
    CHECK("sha256: FIPS-180-4-Vektor", strcmp(ist, soll) == 0);
}

void run_sha256_tests(void) {
    pruefe("", "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855");
    pruefe("abc", "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    pruefe("abcdbcdecdefdefgefghfghighijhijkijkljklmklmnlmnomnopnopq",
           "248d6a61d20638b8e5c026930c3e6039a33ce45964ff2167f6ecedd419db06c1");
}
