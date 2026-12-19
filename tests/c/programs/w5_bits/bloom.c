// FEATURES: lang.prog.data-structures lang.prog.numeric lang.expr.bitwise
// FEATURES: lang.expr.shift lang.expr.subscript lang.stmt.for lang.stmt.while
// FEATURES: lang.decl.struct lang.expr.member lang.init.array
// MODE: run
// EXIT: 0
// ORACLE: any
/* A Bloom filter over a bit array, with double hashing taken from one
 * 64-bit FNV-1a digest split into two 32-bit halves.
 *
 * A fixed dictionary of words is inserted; the filter is then queried with
 * every dictionary word (all must be reported present) and with a set of
 * non-members (only deterministic false positives may appear, and each
 * one is re-checked against the dictionary).  The number of set bits is
 * compared with a direct recount, and the filter is rebuilt at a larger
 * size to show the false-positive rate dropping. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
    unsigned char *bits;
    int m; /* bits */
    int k; /* hashes */
} Bloom;

static uint64_t fnv1a64(const char *s) {
    uint64_t h = 14695981039346656037ull;
    for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
        h ^= *p;
        h *= 1099511628211ull;
    }
    return h;
}

static void bloom_init(Bloom *b, int m, int k) {
    b->m = m;
    b->k = k;
    b->bits = calloc((size_t)((m + 7) / 8), 1);
}

static void bloom_add(Bloom *b, const char *s) {
    uint64_t h = fnv1a64(s);
    uint32_t h1 = (uint32_t)h, h2 = (uint32_t)(h >> 32) | 1u;
    for (int i = 0; i < b->k; i++) {
        int idx = (int)((h1 + (uint32_t)i * h2) % (uint32_t)b->m);
        b->bits[idx >> 3] |= (unsigned char)(1u << (idx & 7));
    }
}

static int bloom_test(const Bloom *b, const char *s) {
    uint64_t h = fnv1a64(s);
    uint32_t h1 = (uint32_t)h, h2 = (uint32_t)(h >> 32) | 1u;
    for (int i = 0; i < b->k; i++) {
        int idx = (int)((h1 + (uint32_t)i * h2) % (uint32_t)b->m);
        if (!((b->bits[idx >> 3] >> (idx & 7)) & 1u))
            return 0;
    }
    return 1;
}

static int bloom_count(const Bloom *b) {
    int n = 0;
    for (int i = 0; i < (b->m + 7) / 8; i++)
        for (int j = 0; j < 8; j++)
            n += (b->bits[i] >> j) & 1u;
    return n;
}

static const char *dict[] = {
    "apple", "apricot", "banana", "blackberry", "blueberry", "cherry",
    "cranberry", "currant", "date", "fig", "gooseberry", "grape",
    "kiwi", "lemon", "lime", "mango", "melon", "mulberry", "nectarine",
    "orange", "papaya", "peach", "pear", "pineapple", "plum", "quince",
    "raspberry", "strawberry", "tangerine", "watermelon",
};
#define ND ((int)(sizeof dict / sizeof dict[0]))

static const char *absent[] = {
    "aardvark", "bicycle", "cinnamon", "dolphin", "elephant", "festival",
    "giraffe", "harbor", "island", "jacket", "kettle", "lantern",
    "meadow", "nectar", "orchid", "penguin", "quartz", "river",
    "saddle", "tunnel", "umbrella", "violin", "walnut", "xylophone",
};
#define NA ((int)(sizeof absent / sizeof absent[0]))

static int in_dict(const char *s) {
    for (int i = 0; i < ND; i++)
        if (strcmp(dict[i], s) == 0)
            return 1;
    return 0;
}

int main(void) {
    Bloom b;
    bloom_init(&b, 1024, 3);
    for (int i = 0; i < ND; i++)
        bloom_add(&b, dict[i]);

    int members = 0;
    for (int i = 0; i < ND; i++)
        members += bloom_test(&b, dict[i]);
    printf("members %d of %d\n", members, ND);

    int fp = 0, listed = 0;
    for (int i = 0; i < NA; i++)
        if (bloom_test(&b, absent[i])) {
            fp++;
            if (!in_dict(absent[i]))
                listed++;
        }
    printf("false_positives=%d bogus=%d\n", fp, listed);

    /* recount the set bits two ways */
    int bits = bloom_count(&b);
    int check = 0;
    for (int i = 0; i < b.m; i++)
        check += (b.bits[i >> 3] >> (i & 7)) & 1u;
    printf("bits=%d check=%d agree=%d\n", bits, check, bits == check);

    /* a larger filter with the same keys must have fewer false positives */
    Bloom big;
    bloom_init(&big, 8192, 4);
    for (int i = 0; i < ND; i++)
        bloom_add(&big, dict[i]);
    int fp2 = 0;
    for (int i = 0; i < NA; i++)
        fp2 += bloom_test(&big, absent[i]);
    printf("fp_small=%d fp_big=%d bits_small=%d bits_big=%d\n", fp, fp2,
           bloom_count(&b), bloom_count(&big));

    /* inserting the same key twice changes nothing */
    int before = bloom_count(&big);
    bloom_add(&big, "apple");
    bloom_add(&big, "apple");
    printf("idempotent=%d\n", bloom_count(&big) == before);
    free(b.bits);
    free(big.bits);
    return 0;
}
