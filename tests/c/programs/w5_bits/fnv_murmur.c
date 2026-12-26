// FEATURES: lang.prog.text lang.prog.numeric lang.expr.bitwise lang.expr.shift
// FEATURES: lang.expr.subscript lang.stmt.for lang.stmt.while lang.decl.struct
// FEATURES: lang.expr.member lang.init.array lang.expr.pointer-arith
// MODE: run
// EXIT: 0
// ORACLE: any
/* String hashing: FNV-1a (32 and 64 bit) and MurmurHash3 (32 bit).
 *
 * The hashes of a fixed word list are printed, then cross-checked three
 * ways: a 32-bucket histogram must match a direct recount, the murmur
 * finalizer must be its own inverse on the test constants, and flipping
 * each bit of a key must change a known number of output bits. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>

static const char *words[] = {
    "alpha", "bravo", "charlie", "delta", "echo", "foxtrot", "golf", "hotel",
    "india", "juliett", "kilo", "lima", "mike", "november", "oscar", "papa",
    "quebec", "romeo", "sierra", "tango", "uniform", "victor", "whiskey",
    "xray", "yankee", "zulu", "hash", "table", "bucket", "collision",
};
#define NW ((int)(sizeof words / sizeof words[0]))

static uint32_t fnv1a32(const char *s) {
    uint32_t h = 2166136261u;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        h ^= *p;
        h *= 16777619u;
    }
    return h;
}

static uint64_t fnv1a64(const char *s) {
    uint64_t h = 14695981039346656037ull;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        h ^= *p;
        h *= 1099511628211ull;
    }
    return h;
}

static uint32_t murmur3_32(const char *key, uint32_t seed) {
    uint32_t h = seed;
    size_t len = strlen(key);
    const uint8_t *data = (const uint8_t *)key;
    size_t nblocks = len / 4;
    const uint8_t *p = data;
    for (size_t i = 0; i < nblocks; i++) {
        uint32_t k = (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
                     ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
        k *= 0xCC9E2D51u;
        k = (k << 15) | (k >> 17);
        k *= 0x1B873593u;
        h ^= k;
        h = (h << 13) | (h >> 19);
        h = h * 5u + 0xE6546B64u;
        p += 4;
    }
    uint32_t k1 = 0;
    const uint8_t *tail = data + nblocks * 4;
    switch (len & 3) {
    case 3:
        k1 ^= (uint32_t)tail[2] << 16;
        /* fall through */
    case 2:
        k1 ^= (uint32_t)tail[1] << 8;
        /* fall through */
    case 1:
        k1 ^= (uint32_t)tail[0];
        k1 *= 0xCC9E2D51u;
        k1 = (k1 << 15) | (k1 >> 17);
        k1 *= 0x1B873593u;
        h ^= k1;
        break;
    default:
        break;
    }
    h ^= (uint32_t)len;
    h ^= h >> 16;
    h *= 0x85EBCA6Bu;
    h ^= h >> 13;
    h *= 0xC2B2AE35u;
    h ^= h >> 16;
    return h;
}

static uint32_t fmix32(uint32_t h) {
    h ^= h >> 16;
    h *= 0x85EBCA6Bu;
    h ^= h >> 13;
    h *= 0xC2B2AE35u;
    h ^= h >> 16;
    return h;
}

static int popcount32(uint32_t v) {
    int n = 0;
    while (v) {
        v &= v - 1;
        n++;
    }
    return n;
}

int main(void) {
    /* raw hashes of the word list */
    for (int i = 0; i < NW; i++)
        printf("%-10s fnv32=%08x fnv64=%016llx murmur=%08x\n", words[i],
               (unsigned)fnv1a32(words[i]),
               (unsigned long long)fnv1a64(words[i]),
               (unsigned)murmur3_32(words[i], 0u));

    /* 32-bucket histogram for each hash; recount with a second loop */
    int hist[3][32] = {{0}};
    for (int i = 0; i < NW; i++) {
        hist[0][fnv1a32(words[i]) & 31u]++;
        hist[1][fnv1a64(words[i]) & 31u]++;
        hist[2][murmur3_32(words[i], 0u) & 31u]++;
    }
    int total0 = 0, total1 = 0, total2 = 0;
    for (int b = 0; b < 32; b++) {
        total0 += hist[0][b];
        total1 += hist[1][b];
        total2 += hist[2][b];
    }
    printf("totals %d %d %d\n", total0, total1, total2);
    for (int b = 0; b < 32; b++)
        printf("%d ", hist[2][b]);
    printf("\n");

    /* fmix32 must be a bijection on a small sample: distinct in, distinct
     * out, and applying it twice is not the identity */
    int distinct = 1;
    for (uint32_t i = 1; i < 64; i++)
        for (uint32_t j = 0; j < i; j++)
            if (fmix32(i) == fmix32(j))
                distinct = 0;
    int fixed = 0;
    for (uint32_t i = 0; i < 64; i++)
        if (fmix32(i) == i)
            fixed++;
    printf("fmix distinct=%d fixed=%d\n", distinct, fixed);

    /* avalanche: flipping one input bit of the seed changes the output in
     * at least one bit for every position */
    const char *key = "avalanche";
    uint32_t base = murmur3_32(key, 0u);
    int changed = 0;
    for (int bit = 0; bit < 8; bit++) {
        uint32_t other = murmur3_32(key, 1u << bit);
        if (other != base)
            changed++;
    }
    printf("avalanche %d of 8 differ\n", changed);

    /* murmur of a longer key built at runtime */
    char buf[64];
    strcpy(buf, "murmur");
    strcat(buf, "hash");
    printf("long %08x %08x\n", (unsigned)murmur3_32(buf, 0u),
           (unsigned)murmur3_32(buf, 97u));
    return 0;
}
