// p04_rational.c -- exact rational arithmetic with long-long fractions.
//
// A reduced Frac type with gcd reduction, exact harmonic numbers and
// sums of reciprocal squares, the Farey sequence F(7) with the
// consecutive-pair property bc - ad = 1, and continued-fraction
// expansion of 355/113 with reconstruction.
//
// FEATURES: lang.prog.numeric lang.decl.struct lang.decl.typedef
// FEATURES: lang.init.struct lang.expr.arith lang.expr.div-mod
// FEATURES: lang.expr.member lang.stmt.for lang.stmt.while lang.stmt.if
// FEATURES: lang.func.definition lang.func.recursion lang.stmt.return
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>

typedef struct {
    long long p, q; /* always reduced, q > 0 */
} Frac;

static long long gcd_ll(long long a, long long b) {
    while (b != 0) {
        long long t = a % b;
        a = b;
        b = t;
    }
    return a;
}

static Frac frac(long long p, long long q) {
    long long g = gcd_ll(p < 0 ? -p : p, q);
    if (g == 0)
        g = 1;
    if (q < 0) {
        q = -q;
        p = -p;
    }
    Frac f = {p / g, q / g};
    return f;
}

static Frac fadd(Frac a, Frac b) {
    return frac(a.p * b.q + b.p * a.q, a.q * b.q);
}

static Frac fmul(Frac a, Frac b) {
    return frac(a.p * b.p, a.q * b.q);
}

static int fcmp(Frac a, Frac b) {
    long long l = a.p * b.q, r = b.p * a.q;
    return l < r ? -1 : (l > r ? 1 : 0);
}

int main(void) {
    /* exact harmonic number H(20) */
    Frac h = frac(0, 1);
    for (int k = 1; k <= 20; k++)
        h = fadd(h, frac(1, k));
    printf("H(20) = %lld/%lld\n", h.p, h.q);

    /* exact sum of 1/k^2 for k = 1..16 */
    Frac s = frac(0, 1);
    for (int k = 1; k <= 16; k++)
        s = fadd(s, frac(1, (long long)k * k));
    printf("sum 1/k^2 (k<=16) = %lld/%lld\n", s.p, s.q);

    /* distributivity and associativity spot checks */
    Frac a = frac(3, 7), b = frac(2, 11), c = frac(5, 13);
    Frac lhs = fmul(a, fadd(b, c));
    Frac rhs = fadd(fmul(a, b), fmul(a, c));
    printf("distrib %s\n", fcmp(lhs, rhs) == 0 ? "ok" : "MISMATCH");
    Frac l2 = fadd(fadd(a, b), c), r2 = fadd(a, fadd(b, c));
    printf("assoc %s\n", fcmp(l2, r2) == 0 ? "ok" : "MISMATCH");

    /* Farey sequence F(7): starts 0/1 1/7 1/6 ... ends 1/1 */
    int n = 7;
    long long a1 = 0, b1 = 1, a2 = 1, b2 = n, count = 2;
    printf("F(7): 0/1 1/7");
    while (!(a2 == 1 && b2 == 1)) {
        long long k = (n + b1) / b2;
        long long a3 = k * a2 - a1, b3 = k * b2 - b1;
        /* consecutive Farey terms satisfy b1*a2 - a1*b2 == 1 */
        if (b1 * a2 - a1 * b2 != 1) {
            printf("\nfarey property MISMATCH at %lld/%lld\n", a2, b2);
            return 1;
        }
        printf(" %lld/%lld", a3, b3);
        a1 = a2;
        b1 = b2;
        a2 = a3;
        b2 = b3;
        count++;
    }
    printf("\nfarey terms=%d property ok\n", (int)count);

    /* 355/113 as a continued fraction, then rebuild it */
    long long num = 355, den = 113;
    long long cf[8];
    int m = 0;
    while (den != 0) {
        cf[m++] = num / den;
        long long t = num % den;
        num = den;
        den = t;
    }
    printf("cf(355/113) = [%lld", cf[0]);
    for (int i = 1; i < m; i++)
        printf(";%lld", cf[i]);
    printf("] len=%d\n", m);
    long long rn = cf[m - 1], rd = 1;
    for (int i = m - 2; i >= 0; i--) {
        long long t = rn;
        rn = cf[i] * rn + rd;
        rd = t;
    }
    printf("rebuild = %lld/%lld %s\n", rn, rd,
           rn == 355 && rd == 113 ? "ok" : "MISMATCH");
    return 0;
}
