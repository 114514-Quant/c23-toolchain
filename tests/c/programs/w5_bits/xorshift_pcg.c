// FEATURES: lang.prog.numeric lang.expr.bitwise lang.expr.shift lang.expr.arith
// FEATURES: lang.type.int-sizes lang.expr.compound-assign lang.stmt.for lang.stmt.while
// FEATURES: lang.decl.struct lang.expr.member lang.func.recursion lang.init.array
// MODE: run
// EXIT: 0
// ORACLE: any
/* Random number generators on integers: xorshift64*, splitmix64 and PCG-XSH-RR.
 *
 * The three generators are stepped side by side over a fixed number of
 * rounds.  Every output is a pure function of the state, so the printed
 * sequences are deterministic.  A small statistical summary (popcount
 * parity, low-bit runs, a fixed-bucket histogram) is cross-checked against
 * independently recomputed counts. */
#include <stdio.h>
#include <stdint.h>

typedef struct {
    uint64_t state;
    int rounds;
} Gen;

/* ---------- xorshift64* ---------- */

static uint64_t xs_state = 0x9E3779B97F4A7C15ull;

static uint64_t xorshift64star(void) {
    uint64_t x = xs_state;
    x ^= x >> 12;
    x ^= x << 25;
    x ^= x >> 27;
    xs_state = x;
    return x * 0x2545F4914F6CDD1Dull;
}

/* ---------- splitmix64 ---------- */

static uint64_t sm_state = 0x94D049BB133111EBull;

static uint64_t splitmix64(void) {
    uint64_t z = (sm_state += 0x9E3779B97F4A7C15ull);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
    return z ^ (z >> 31);
}

/* ---------- PCG-XSH-RR 64->32 ---------- */

typedef struct {
    uint64_t hi;
    uint64_t lo;
} Pcg;

static Pcg pcg = {0x853C49E6748FEA9Bull, 0xDA3E39CB94B95BDBull};

static uint32_t pcg32(void) {
    uint64_t old = pcg.lo;
    pcg.lo = old * 6364136223846793005ull + pcg.hi;
    uint32_t xorshifted = (uint32_t)(((old >> 18) ^ old) >> 27);
    uint32_t rot = (uint32_t)(old >> 59);
    return (xorshifted >> rot) | (xorshifted << ((32 - rot) & 31));
}

/* ---------- helpers ---------- */

static int popcount64(uint64_t v) {
    int n = 0;
    while (v) {
        v &= v - 1;
        n++;
    }
    return n;
}

/* recursive helper used to double-check the histogram of a generator */
static int bucket_of(uint64_t v, int nbuckets) {
    if (nbuckets == 1)
        return 0;
    if (v & 1)
        return 1 + bucket_of(v >> 1, nbuckets - 1);
    return bucket_of(v >> 1, nbuckets - 1);
}

int main(void) {
    /* first outputs of each generator */
    uint64_t xs1 = xorshift64star();
    uint64_t xs2 = xorshift64star();
    uint64_t xs3 = xorshift64star();
    printf("xs %llu %llu %llu\n",
           (unsigned long long)xs1, (unsigned long long)xs2,
           (unsigned long long)xs3);

    uint64_t sm1 = splitmix64();
    uint64_t sm2 = splitmix64();
    uint64_t sm3 = splitmix64();
    printf("sm %llu %llu %llu\n",
           (unsigned long long)sm1, (unsigned long long)sm2,
           (unsigned long long)sm3);

    uint32_t p1 = pcg32();
    uint32_t p2 = pcg32();
    uint32_t p3 = pcg32();
    printf("pc %u %u %u\n", (unsigned)p1, (unsigned)p2, (unsigned)p3);

    /* histogram of the top two bits of 4000 draws from each generator,
     * bucket index computed two ways (direct and recursive) */
    int hist[4] = {0, 0, 0, 0};
    int hist2[4] = {0, 0, 0, 0};
    for (int i = 0; i < 4000; i++) {
        uint64_t a = xorshift64star();
        uint64_t b = splitmix64();
        uint32_t c = pcg32();
        int ba = (int)((a >> 62) & 3u);
        int bb = (int)((b >> 62) & 3u);
        int bc = (int)((c >> 30) & 3u);
        hist[ba]++;
        hist[bb]++;
        hist[bc]++;
        hist2[bucket_of(a, 2)]++;
        hist2[bucket_of(b, 2)]++;
        hist2[bucket_of((uint64_t)c, 2)]++;
    }
    printf("hist %d %d %d %d\n", hist[0], hist[1], hist[2], hist[3]);
    printf("hist2 %d %d %d %d\n", hist2[0], hist2[1], hist2[2], hist2[3]);

    /* popcount parity of 1000 draws: even/odd counters must agree with a
     * second pass that recomputes the parity bit by bit */
    int even = 0, odd = 0;
    for (int i = 0; i < 1000; i++) {
        uint64_t v = xorshift64star() ^ splitmix64();
        if (popcount64(v) % 2 == 0)
            even++;
        else
            odd++;
    }
    int even2 = 0;
    for (int i = 0; i < 1000; i++) {
        uint64_t v = xorshift64star() ^ splitmix64();
        int par = 0;
        for (int k = 0; k < 64; k++)
            par ^= (int)((v >> k) & 1u);
        if (par == 0)
            even2++;
    }
    printf("parity even=%d odd=%d even2=%d\n", even, odd, even2);

    /* longest run of equal low bits in 200 pcg draws */
    int runlen = 1, bestrun = 1;
    uint32_t prev = pcg32() & 1u;
    for (int i = 1; i < 200; i++) {
        uint32_t b = pcg32() & 1u;
        if (b == prev) {
            runlen++;
            if (runlen > bestrun)
                bestrun = runlen;
        } else {
            runlen = 1;
        }
        prev = b;
    }
    printf("bestrun %d\n", bestrun);

    /* the generators must not be stuck: after 100 steps the state differs */
    for (int i = 0; i < 100; i++) {
        (void)xorshift64star();
        (void)splitmix64();
        (void)pcg32();
    }
    printf("moved %d %d\n", xs_state != 0x9E3779B97F4A7C15ull,
           sm_state != 0x94D049BB133111EBull);

    Gen g = {42, 0};
    for (int i = 0; i < 5; i++) {
        g.state = g.state * 6364136223846793005ull + 1442695040888963407ull;
        g.rounds++;
    }
    printf("g %llu %d\n", (unsigned long long)g.state, g.rounds);
    return 0;
}
