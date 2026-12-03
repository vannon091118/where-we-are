#include "simcore.h"

#include <string.h>
#include <limits.h>

/* -------------------------------------------------------------
 * SHA-256 (FIPS 180-4) – selbstdurchgehende Implementierung.
 * Fuer kanonische Zustands-Hashes und reproduzierbare Byte-Pruefungen.
 * ------------------------------------------------------------- */

#define ROTR(x, n) (((x) >> (n)) | ((x) << (32 - (n))))

static const uint32_t k[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5,
    0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3,
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc,
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7,
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13,
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3,
    0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5,
    0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208,
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

static uint32_t load_be32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16) |
           ((uint32_t)p[2] << 8)  | ((uint32_t)p[3]);
}

static void store_be32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static void sha256_block(uint32_t state[8], const uint8_t block[64]) {
    uint32_t w[64];
    for (int i = 0; i < 16; i++)
        w[i] = load_be32(block + i * 4);
    for (int i = 16; i < 64; i++) {
        uint32_t s0 = ROTR(w[i - 15], 7) ^ ROTR(w[i - 15], 18) ^ (w[i - 15] >> 3);
        uint32_t s1 = ROTR(w[i - 2], 17) ^ ROTR(w[i - 2], 19) ^ (w[i - 2] >> 10);
        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }
    uint32_t a = state[0], b = state[1], c = state[2], d = state[3];
    uint32_t e = state[4], f = state[5], g = state[6], h = state[7];
    for (int i = 0; i < 64; i++) {
        uint32_t S1 = ROTR(e, 6) ^ ROTR(e, 11) ^ ROTR(e, 25);
        uint32_t ch = (e & f) ^ (~e & g);
        uint32_t temp1 = h + S1 + ch + k[i] + w[i];
        uint32_t S0 = ROTR(a, 2) ^ ROTR(a, 13) ^ ROTR(a, 22);
        uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
        uint32_t temp2 = S0 + maj;
        h = g; g = f; f = e; e = d + temp1;
        d = c; c = b; b = a; a = temp1 + temp2;
    }
    state[0] += a; state[1] += b; state[2] += c; state[3] += d;
    state[4] += e; state[5] += f; state[6] += g; state[7] += h;
}

simcore_result_t simcore_sha256(const uint8_t *data, size_t len, uint8_t out_hash[32]) {
    if (!out_hash || (!data && len > 0)) return SIMCORE_ERR_INVALID_ARG;
    uint32_t state[8] = {
        0x6a09e667, 0xbb67ae85, 0x3c6ef372, 0xa54ff53a,
        0x510e527f, 0x9b05688c, 0x1f83d9ab, 0x5be0cd19
    };
    size_t offset = 0;
    while (offset + 64 <= len) {
        sha256_block(state, data + offset);
        offset += 64;
    }
    /* Restliche Daten + Padding in den letzten Block(e). */
    uint8_t block[64];
    size_t rest = len - offset;
    if (rest) memcpy(block, data + offset, rest);
    block[rest] = 0x80;
    if (rest + 1 + 8 > 64) {
        memset(block + rest + 1, 0, 64 - rest - 1);
        sha256_block(state, block);
        memset(block, 0, 64);
    } else {
        memset(block + rest + 1, 0, 56 - rest - 1);
    }
    uint64_t bit_len = (uint64_t)len * 8;
    for (int i = 0; i < 8; ++i)
        block[56 + i] = (uint8_t)(bit_len >> ((7 - i) * 8));
    sha256_block(state, block);
    for (int i = 0; i < 8; i++)
        store_be32(out_hash + i * 4, state[i]);
    return SIMCORE_OK;
}

/* -------------------------------------------------------------
 * Fixed-Point Arithmetik (Skalierung 10^6).
 * ------------------------------------------------------------- */

#define FIXED_SCALE INT64_C(1000000)

static void multiply_u64_wide(uint64_t a, uint64_t b, uint64_t *high, uint64_t *low) {
    uint64_t a0=(uint32_t)a, a1=a>>32;
    uint64_t b0=(uint32_t)b, b1=b>>32;
    uint64_t w0=a0*b0;
    uint64_t t=a1*b0+(w0>>32);
    uint64_t w1=t&UINT64_C(0xffffffff);
    uint64_t w2=t>>32;
    w1+=a0*b1;
    *high=a1*b1+w2+(w1>>32);
    *low=(w1<<32)|(w0&UINT64_C(0xffffffff));
}

static uint64_t divide_u128_u64(uint64_t high, uint64_t low, uint64_t divisor, int *overflow) {
    uint64_t quotient=0, remainder=0;
    *overflow=0;
    for(int bit=127;bit>=0;--bit) {
        uint64_t incoming=bit>=64 ? ((high>>(bit-64))&1u) : ((low>>bit)&1u);
        remainder=(remainder<<1)|incoming;
        if(remainder>=divisor) {
            remainder-=divisor;
            if(bit>=64) *overflow=1;
            else quotient|=UINT64_C(1)<<bit;
        }
    }
    return quotient;
}

simcore_fixed_t simcore_fixed_from_int(int64_t value) {
    if(value>INT64_MAX/FIXED_SCALE) return INT64_MAX;
    if(value<INT64_MIN/FIXED_SCALE) return INT64_MIN;
    return value*FIXED_SCALE;
}

simcore_fixed_t simcore_fixed_mul(simcore_fixed_t a, simcore_fixed_t b) {
    int negative=(a<0)!=(b<0);
    uint64_t ua=a<0 ? (uint64_t)(-(a+1))+1u : (uint64_t)a;
    uint64_t ub=b<0 ? (uint64_t)(-(b+1))+1u : (uint64_t)b;
    uint64_t high,low;
    multiply_u64_wide(ua,ub,&high,&low);
    int overflow=0;
    uint64_t magnitude=divide_u128_u64(high,low,(uint64_t)FIXED_SCALE,&overflow);
    if(overflow) return negative ? INT64_MIN : INT64_MAX;
    if(negative) {
        if(magnitude>=((uint64_t)INT64_MAX+1u)) return INT64_MIN;
        return -(int64_t)magnitude;
    }
    if(magnitude>(uint64_t)INT64_MAX) return INT64_MAX;
    return (int64_t)magnitude;
}

int64_t simcore_fixed_to_int(simcore_fixed_t value) { return value/FIXED_SCALE; }
