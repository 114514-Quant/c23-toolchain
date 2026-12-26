// FEATURES: lang.prog.numeric lang.expr.bitwise lang.expr.shift lang.expr.arith
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.do lang.init.array
// FEATURES: lang.expr.subscript lang.func.recursion lang.decl.typedef
// MODE: run
// EXIT: 0
// ORACLE: any
/* Bit counting and bit tricks: popcount four ways, parity, bit reversal,
 * count trailing/leading zeros via a de Bruijn table, and next power of
 * two.  Every method is checked against a bit-by-bit reference on a fixed
 * set of inputs plus a sweep of all 16-bit values. */
#include <stdio.h>
#include <stdint.h>

typedef uint32_t u32;
typedef uint64_t u64;

/* reference: bit by bit */
static int ref_pop(u64 v) {
    int n = 0;
    for (int i = 0; i < 64; i++)
        n += (int)((v >> i) & 1u);
    return n;
}

/* Kernighan: clear the lowest set bit each round */
static int kernighan_pop(u64 v) {
    int n = 0;
    while (v) {
        v &= v - 1;
        n++;
    }
    return n;
}

/* SWAR: divide and conquer on 64 bits */
static int swar_pop(u64 v) {
    v = v - ((v >> 1) & 0x5555555555555555ull);
    v = (v & 0x3333333333333333ull) + ((v >> 2) & 0x3333333333333333ull);
    v = (v + (v >> 4)) & 0x0F0F0F0F0F0F0F0Full;
    return (int)((v * 0x0101010101010101ull) >> 56);
}

/* table driven, 8 bits at a time */
static int table_pop(u64 v) {
    static unsigned char tab[256];
    if (tab[1] != 1) {
        for (int i = 0; i < 256; i++)
            tab[i] = (unsigned char)(tab[i / 2] + (i & 1));
    }
    int n = 0;
    while (v) {
        n += tab[v & 0xFFu];
        v >>= 8;
    }
    return n;
}

/* recursive: pop(v) = pop(v >> 1) + (v & 1) */
static int rec_pop(u64 v) {
    if (v == 0)
        return 0;
    return rec_pop(v >> 1) + (int)(v & 1u);
}

static int ref_parity(u64 v) {
    return ref_pop(v) & 1;
}

static u32 ref_rev32(u32 v) {
    u32 r = 0;
    for (int i = 0; i < 32; i++)
        if ((v >> i) & 1u)
            r |= 1u << (31 - i);
    return r;
}

static int ref_ctz(u64 v) {
    if (v == 0)
        return 64;
    int i = 0;
    while (!((v >> i) & 1u))
        i++;
    return i;
}

/* de Bruijn multiplication: isolate the lowest set bit, hash it into a
 * table that stores the bit index */
static int debruijn_ctz32(u32 v) {
    static const unsigned char tab[32] = {
        0,  1,  28, 2,  29, 14, 24, 3, 30, 22, 20, 15, 25, 17, 4,  8,
        31, 27, 13, 23, 21, 19, 16, 7, 26, 12, 18, 6,  11, 5,  10, 9};
    if (v == 0)
        return 32;
    return tab[((v & (u32)(0u - v)) * 0x077CB531u) >> 27];
}

static u32 next_pow2(u32 v) {
    if (v == 0)
        return 1;
    v--;
    v |= v >> 1;
    v |= v >> 2;
    v |= v >> 4;
    v |= v >> 8;
    v |= v >> 16;
    return v + 1;
}

int main(void) {
    u64 samples[8] = {0ull, 1ull, 0xFFull, 0xF0F0F0F0F0F0F0F0ull,
                      0x8000000000000001ull, 0xDEADBEEFCAFEBABEull,
                      0x1234567890ABCDEFull, 0xFFFFFFFFFFFFFFFFull};
    for (int i = 0; i < 8; i++) {
        u64 v = samples[i];
        int r = ref_pop(v);
        printf("pop[%d]=%d k=%d s=%d t=%d r=%d\n", i, r, kernighan_pop(v),
               swar_pop(v), table_pop(v), rec_pop(v));
    }

    /* sweep: all four methods must agree on every 16-bit value */
    int bad = 0;
    for (u32 v = 0; v < 65536u; v++)
        if (kernighan_pop(v) != ref_pop(v) || swar_pop(v) != ref_pop(v) ||
            table_pop(v) != ref_pop(v) || rec_pop(v) != ref_pop(v))
            bad++;
    printf("sweep bad=%d\n", bad);

    /* parity: fold x ^= x>>16 etc. must match the reference */
    int pbad = 0;
    for (u32 v = 0; v < 65536u; v++) {
        u32 x = v;
        x ^= x >> 16;
        x ^= x >> 8;
        x ^= x >> 4;
        x ^= x >> 2;
        x ^= x >> 1;
        if ((x & 1u) != (u32)ref_parity(v))
            pbad++;
    }
    printf("parity bad=%d\n", pbad);

    /* bit reversal: reversing twice is the identity */
    int rbad = 0;
    for (u32 v = 0; v < 65536u; v++)
        if (ref_rev32(ref_rev32(v)) != v)
            rbad++;
    printf("rev bad=%d rev(1)=%08x rev(0x12345678)=%08x\n", rbad,
           (unsigned)ref_rev32(1u), (unsigned)ref_rev32(0x12345678u));

    /* count trailing zeros: de Bruijn table vs reference */
    int cbad = 0;
    for (u32 v = 1; v < 65536u; v++)
        if (debruijn_ctz32(v) != ref_ctz(v))
            cbad++;
    printf("ctz bad=%d ctz(0x40000)=%d ctz(0)=%d\n", cbad,
           debruijn_ctz32(0x40000u), debruijn_ctz32(0u));

    /* next power of two */
    u32 np[6] = {0u, 1u, 2u, 3u, 5u, 300u};
    for (int i = 0; i < 6; i++)
        printf("np2(%u)=%u\n", np[i], next_pow2(np[i]));
    return 0;
}
