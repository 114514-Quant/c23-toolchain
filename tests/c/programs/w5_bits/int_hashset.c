// FEATURES: lang.prog.data-structures lang.prog.numeric lang.expr.bitwise
// FEATURES: lang.expr.shift lang.expr.subscript lang.stmt.for lang.stmt.while
// FEATURES: lang.decl.struct lang.expr.member lang.init.array lang.stmt.if
// MODE: run
// EXIT: 0
// ORACLE: any
/* An open-addressing hash set of 32-bit integers with linear probing and
 * tombstones, grown by rehashing.
 *
 * The set is filled with a quadratic sequence, probed, hit with deletions
 * and re-insertions, then grown past its load-factor limit.  Every probe
 * sequence step uses a triangular increment so the table size can stay a
 * power of two.  The final contents are dumped in table order and
 * cross-checked against a sorted reference array. */
#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint32_t *keys;   /* 0 = empty, 1 = tombstone, else key+2 */
    int cap;          /* power of two */
    int size;         /* live elements */
    int used;         /* live + tombstones */
    int rehashes;
    long probes;
} Set;

static uint32_t mix32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7FEB352Du;
    x ^= x >> 15;
    x *= 0x846CA68Bu;
    x ^= x >> 16;
    return x;
}

static void set_init(Set *s, int cap) {
    s->keys = calloc((size_t)cap, sizeof(uint32_t));
    s->cap = cap;
    s->size = 0;
    s->used = 0;
    s->rehashes = 0;
    s->probes = 0;
}

static void set_put(Set *s, uint32_t key);

static void set_grow(Set *s) {
    int oldcap = s->cap;
    uint32_t *old = s->keys;
    s->cap = oldcap * 2;
    s->keys = calloc((size_t)s->cap, sizeof(uint32_t));
    s->size = 0;
    s->used = 0;
    for (int i = 0; i < oldcap; i++)
        if (old[i] >= 2)
            set_put(s, old[i] - 2);
    free(old);
    s->rehashes++;
}

static int set_find(Set *s, uint32_t key, int *insert_pos) {
    uint32_t h = mix32(key);
    int mask = s->cap - 1;
    int i = (int)(h & (uint32_t)mask);
    int first = -1;
    for (;;) {
        s->probes++;
        uint32_t slot = s->keys[i];
        if (slot == 0) {
            if (insert_pos)
                *insert_pos = first >= 0 ? first : i;
            return 0;
        }
        if (slot == 1) {
            if (first < 0)
                first = i;
        } else if (slot - 2 == key) {
            if (insert_pos)
                *insert_pos = i;
            return 1;
        }
        i = (i + 1) & mask;
    }
}

static void set_put(Set *s, uint32_t key) {
    int pos;
    if (set_find(s, key, &pos))
        return;
    s->keys[pos] = key + 2;
    s->size++;
    s->used++;
    if (s->used * 4 >= s->cap * 3)
        set_grow(s);
}

static int set_del(Set *s, uint32_t key) {
    int pos;
    if (!set_find(s, key, &pos))
        return 0;
    s->keys[pos] = 1;
    s->size--;
    return 1;
}

static int set_has(Set *s, uint32_t key) {
    return set_find(s, key, 0);
}

/* insertion sort, since the oracle runtime has no qsort */
static void sort_u32(uint32_t *v, int n) {
    for (int i = 1; i < n; i++) {
        uint32_t key = v[i];
        int j = i - 1;
        while (j >= 0 && v[j] > key) {
            v[j + 1] = v[j];
            j--;
        }
        v[j + 1] = key;
    }
}

int main(void) {
    Set s;
    set_init(&s, 16);

    /* insert 0, 1, 4, 9, ... i^2 mod 1000 for i < 200 (duplicates included) */
    for (int i = 0; i < 200; i++)
        set_put(&s, (uint32_t)((i * i) % 1000));
    printf("after_squares size=%d cap=%d rehashes=%d\n", s.size, s.cap,
           s.rehashes);

    /* membership must match a brute-force recomputation of the sequence */
    int consistent = 1, present = 0;
    for (int v = 0; v < 1000; v++) {
        int expect = 0;
        for (int i = 0; i < 200; i++)
            if ((i * i) % 1000 == v)
                expect = 1;
        if (set_has(&s, (uint32_t)v)) {
            present++;
            if (!expect)
                consistent = 0;
        } else if (expect) {
            consistent = 0;
        }
    }
    printf("present=%d consistent=%d\n", present, consistent);

    /* delete the members produced by odd i */
    int deleted = 0;
    for (int i = 1; i < 200; i += 2) {
        uint32_t k = (uint32_t)((i * i) % 1000);
        if (set_del(&s, k))
            deleted++;
    }
    printf("deleted_odd=%d size=%d\n", deleted, s.size);
    int still = 0;
    for (int i = 0; i < 200; i++)
        if (set_has(&s, (uint32_t)((i * i) % 1000)))
            still++;
    printf("has_after_del=%d\n", still);

    /* grow with 500 fresh keys */
    for (int i = 0; i < 500; i++)
        set_put(&s, (uint32_t)(1000 + 7 * i));
    printf("after_grow size=%d cap=%d rehashes=%d\n", s.size, s.cap,
           s.rehashes);

    /* dump in table order, then verify against a sorted reference built
     * from the same membership rules (even i, plus the 7*i family) */
    uint32_t ref[1024];
    int m = 0;
    for (int i = 0; i < 200; i += 2)
        ref[m++] = (uint32_t)((i * i) % 1000);
    for (int i = 0; i < 500; i++)
        ref[m++] = (uint32_t)(1000 + 7 * i);
    sort_u32(ref, m);
    uint32_t *dump = malloc((size_t)s.size * sizeof(uint32_t));
    int n = 0;
    for (int i = 0; i < s.cap; i++)
        if (s.keys[i] >= 2)
            dump[n++] = s.keys[i] - 2;
    sort_u32(dump, n);
    int same = n == m;
    for (int i = 0; same && i < n; i++)
        if (dump[i] != ref[i])
            same = 0;
    printf("dump n=%d m=%d same=%d first=%u last=%u\n", n, m, same, dump[0],
           dump[n - 1]);
    printf("probes=%ld avg_probes_per_key=%d\n", s.probes,
           (int)(s.probes / (long)(s.size + 1)));
    free(dump);
    free(s.keys);
    return 0;
}
