// FEATURES: lang.prog.data-structures lang.prog.numeric lang.expr.bitwise
// FEATURES: lang.expr.shift lang.expr.subscript lang.stmt.for lang.stmt.while
// FEATURES: lang.decl.struct lang.expr.member lang.init.array lang.func.recursion
// MODE: run
// EXIT: 0
// ORACLE: any
/* Bit sets over an array of 64-bit words.
 *
 * A small bitset API (set/clear/flip/test, union, intersection, difference,
 * subset test) is exercised on fixed patterns, then used twice: a sieve of
 * Eratosthenes and a reachability closure over a directed graph.  Every
 * aggregate is cross-checked against a plain byte-per-element reference
 * implementation. */
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

typedef struct {
    uint64_t *w;
    int nbits;
} Bitset;

static int words_for(int nbits) {
    return (nbits + 63) / 64;
}

static Bitset bs_new(int nbits) {
    Bitset b;
    b.nbits = nbits;
    b.w = calloc((size_t)words_for(nbits), sizeof(uint64_t));
    return b;
}

static void bs_set(Bitset *b, int i) {
    b->w[i >> 6] |= 1ull << (i & 63);
}

static void bs_clear(Bitset *b, int i) {
    b->w[i >> 6] &= ~(1ull << (i & 63));
}

static void bs_flip(Bitset *b, int i) {
    b->w[i >> 6] ^= 1ull << (i & 63);
}

static int bs_test(const Bitset *b, int i) {
    return (int)((b->w[i >> 6] >> (i & 63)) & 1u);
}

static void bs_union(Bitset *d, const Bitset *a, const Bitset *b) {
    for (int i = 0; i < words_for(d->nbits); i++)
        d->w[i] = a->w[i] | b->w[i];
}

static void bs_inter(Bitset *d, const Bitset *a, const Bitset *b) {
    for (int i = 0; i < words_for(d->nbits); i++)
        d->w[i] = a->w[i] & b->w[i];
}

static void bs_diff(Bitset *d, const Bitset *a, const Bitset *b) {
    for (int i = 0; i < words_for(d->nbits); i++)
        d->w[i] = a->w[i] & ~b->w[i];
}

static int bs_popcount(const Bitset *b) {
    int n = 0;
    for (int i = 0; i < words_for(b->nbits); i++) {
        uint64_t v = b->w[i];
        while (v) {
            v &= v - 1;
            n++;
        }
    }
    return n;
}

static int bs_subset(const Bitset *a, const Bitset *b) {
    for (int i = 0; i < words_for(a->nbits); i++)
        if (a->w[i] & ~b->w[i])
            return 0;
    return 1;
}

/* reference model: one byte per element */
static void ref_sieve(unsigned char *p, int n) {
    memset(p, 1, (size_t)n);
    p[0] = p[1] = 0;
    for (int i = 2; i * i < n; i++)
        if (p[i])
            for (int j = i * i; j < n; j += i)
                p[j] = 0;
}

int main(void) {
    /* basic API on a 200-bit set */
    Bitset a = bs_new(200), b = bs_new(200);
    for (int i = 0; i < 200; i += 3)
        bs_set(&a, i);
    for (int i = 0; i < 200; i += 5)
        bs_set(&b, i);
    Bitset u = bs_new(200), x = bs_new(200), d = bs_new(200);
    bs_union(&u, &a, &b);
    bs_inter(&x, &a, &b);
    bs_diff(&d, &a, &b);
    printf("pop a=%d b=%d u=%d x=%d d=%d\n", bs_popcount(&a), bs_popcount(&b),
           bs_popcount(&u), bs_popcount(&x), bs_popcount(&d));
    printf("subset x<=a %d d<=a %d u>=a %d\n", bs_subset(&x, &a),
           bs_subset(&d, &a), bs_subset(&a, &u));

    /* flip and clear round-trip */
    Bitset t = bs_new(200);
    for (int i = 0; i < 200; i++)
        bs_set(&t, i);
    for (int i = 0; i < 200; i += 2)
        bs_flip(&t, i);
    int odd = bs_popcount(&t);
    for (int i = 1; i < 200; i += 2)
        bs_clear(&t, i);
    printf("odd=%d after_clear=%d\n", odd, bs_popcount(&t));

    /* sieve of Eratosthenes up to 10000, cross-checked */
    int N = 10000;
    Bitset comp = bs_new(N);
    for (int i = 2; i * i < N; i++)
        if (!bs_test(&comp, i))
            for (int j = i * i; j < N; j += i)
                bs_set(&comp, j);
    int nprimes = 0;
    for (int i = 2; i < N; i++)
        if (!bs_test(&comp, i))
            nprimes++;
    unsigned char ref[10000];
    ref_sieve(ref, N);
    int refcount = 0, agree = 1;
    for (int i = 2; i < N; i++) {
        if (ref[i])
            refcount++;
        if (ref[i] == bs_test(&comp, i))
            agree = 0;
    }
    printf("primes %d ref %d agree %d\n", nprimes, refcount, agree);
    printf("p100 ");
    int shown = 0;
    for (int i = 2; i < N && shown < 10; i++)
        if (!bs_test(&comp, i)) {
            printf("%d ", i);
            shown++;
        }
    printf("\n");
    printf("p_last ");
    for (int i = N - 1; i >= 2; i--)
        if (!bs_test(&comp, i)) {
            printf("%d\n", i);
            break;
        }

    /* transitive closure of a fixed digraph by repeated edge composition */
    int E = 8;
    static const int edges[8][2] = {
        {0, 1}, {1, 2}, {2, 3}, {3, 0}, {2, 4}, {4, 5}, {5, 6}, {6, 4}};
    Bitset reach[7];
    for (int i = 0; i < 7; i++) {
        reach[i] = bs_new(7);
        bs_set(&reach[i], i);
    }
    for (int k = 0; k < 7; k++)
        for (int e = 0; e < E; e++) {
            int s = edges[e][0], t = edges[e][1];
            for (int v = 0; v < 7; v++)
                if (bs_test(&reach[v], s))
                    bs_set(&reach[v], t);
        }
    int total = 0;
    for (int i = 0; i < 7; i++)
        total += bs_popcount(&reach[i]);
    printf("closure total=%d reach0=%d reach4=%d\n", total,
           bs_popcount(&reach[0]), bs_popcount(&reach[4]));
    printf("0->6 %d 6->0 %d 5->3 %d\n", bs_test(&reach[0], 6),
           bs_test(&reach[6], 0), bs_test(&reach[4], 3));
    free(a.w);
    free(b.w);
    free(u.w);
    free(x.w);
    free(d.w);
    free(t.w);
    free(comp.w);
    for (int i = 0; i < 7; i++)
        free(reach[i].w);
    return 0;
}
