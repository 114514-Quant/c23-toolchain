// p07_sieve.c -- segmented sieve of Eratosthenes up to one million.
//
// Collects all primes below 10^6 into an array, then answers prime
// counting, twin-prime, largest-prime, prime-sum and Goldbach queries
// from it.
//
// FEATURES: lang.prog.numeric lang.decl.array-declarator lang.init.array
// FEATURES: lang.expr.arith lang.expr.div-mod lang.expr.subscript
// FEATURES: lang.expr.compound-assign lang.expr.relational
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.stmt.return
// FEATURES: lang.func.definition lang.decl.static-local lang.expr.cast
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>
#include <string.h>

#define LIMIT 1000000
#define SEG 32768
#define MAXPRIMES 80000

static unsigned int primes[MAXPRIMES];
static int nprimes;

static void sieve(void) {
    static unsigned char comp[SEG];
    nprimes = 0;
    for (long long lo = 2; lo <= LIMIT; lo += SEG) {
        long long hi = lo + SEG - 1;
        if (hi > LIMIT)
            hi = LIMIT;
        memset(comp, 0, (size_t)(hi - lo + 1));
        for (long long p = 2; p * p <= hi; p++) {
            long long start = (lo + p - 1) / p * p;
            if (start < p * p)
                start = p * p;
            for (long long j = start; j <= hi; j += p)
                comp[j - lo] = 1;
        }
        for (long long n = lo; n <= hi; n++)
            if (!comp[n - lo])
                primes[nprimes++] = (unsigned int)n;
    }
}

/* smallest index i with primes[i] >= n */
static int lower_bound(unsigned int n) {
    int lo = 0, hi = nprimes;
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2;
        if (primes[mid] < n)
            lo = mid + 1;
        else
            hi = mid;
    }
    return lo;
}

int main(void) {
    sieve();

    for (int k = 1; k <= 6; k++) {
        int lim = 1;
        for (int t = 0; t < k; t++)
            lim *= 10;
        printf("pi(10^%d) = %d\n", k, lower_bound((unsigned int)lim + 1));
    }

    /* twin pairs: consecutive primes differing by 2 */
    long long twins = 0;
    for (int i = 1; i < nprimes; i++)
        if (primes[i] - primes[i - 1] == 2)
            twins++;
    printf("twins below 10^6: %lld\n", twins);
    printf("largest prime below 10^6: %u\n", primes[nprimes - 1]);

    long long sum = 0;
    for (int i = 0; i < nprimes; i++)
        sum += primes[i];
    printf("sum of primes below 10^6: %lld\n", sum);

    /* Goldbach: every even n > 2 is p + q; count representations with
     * p <= q by walking the prime array with two indices. */
    int evens[] = {98, 1000, 10000, 99998};
    for (unsigned e = 0; e < sizeof evens / sizeof evens[0]; e++) {
        int n = evens[e], reps = 0, first_p = 0;
        int i = lower_bound((unsigned int)(n / 2) + 1) - 1;
        for (int j = i; j >= 0; j--) {
            unsigned int p = primes[j], q = (unsigned int)(n - p);
            int k = lower_bound(q);
            if (k < nprimes && primes[k] == q) {
                if (reps == 0)
                    first_p = (int)p;
                reps++;
            }
        }
        printf("goldbach %d = %d + %d (%d representations)\n", n, first_p,
               n - first_p, reps);
    }
    return 0;
}
