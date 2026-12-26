// p05_fixed.c -- Q16.16 fixed-point arithmetic.
//
// Multiply, divide, Newton square root and Taylor sine/cosine in 32-bit
// fixed point, printed through a manual decimal converter (no floating
// point anywhere).  Self-checks: sin^2 + cos^2 = 1 and sqrt(x)^2 = x.
//
// FEATURES: lang.prog.numeric lang.expr.shift lang.expr.bitwise
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if
// FEATURES: lang.func.definition lang.stmt.return lang.expr.cast
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>

typedef long long fixed; /* Q16.16 in a 64-bit holder */

#define FRAC 16
#define ONE (1LL << FRAC)
#define PI_HALF 102944LL /* pi/2 ~ 1.5707963 * 65536 */
#define PI 205887LL
#define TWO_PI 411775LL

static fixed fmul(fixed a, fixed b) {
    return (a * b) >> FRAC;
}

static fixed fdiv(fixed a, fixed b) {
    return (a << FRAC) / b;
}

static fixed itof(int x) {
    return (fixed)x << FRAC;
}

/* print with 5 fractional digits (truncated) */
static void fprint(fixed v) {
    long long ip = v >> FRAC;
    unsigned long long fr = (unsigned long long)v & 0xFFFF;
    if (v < 0) {
        putchar('-');
        ip = -ip;
        fr = (unsigned long long)(-v) & 0xFFFF;
    }
    printf("%lld.", ip);
    for (int k = 0; k < 5; k++) {
        fr *= 10;
        putchar((char)('0' + (fr >> FRAC)));
        fr &= 0xFFFF;
    }
}

/* sqrt(v) in Q16.16: solve x^2 = v * 2^16 by integer Newton, then
 * adjust so the result is the exact floor. */
static fixed fsqrt(fixed v) {
    if (v <= 0)
        return 0;
    unsigned long long w = (unsigned long long)v << 16;
    unsigned long long x = 1ULL << 24;
    for (int i = 0; i < 60; i++)
        x = (x + w / x) >> 1;
    while (x * x > w)
        x--;
    while ((x + 1) * (x + 1) <= w)
        x++;
    return (fixed)x;
}

/* Taylor sine on [0, PI/2] */
static fixed fsin(fixed x) {
    fixed x2 = fmul(x, x);
    fixed t = x, sum = x;
    for (int k = 1; k <= 4; k++) {
        t = -fmul(t, x2) / ((2 * k) * (2 * k + 1));
        sum += t;
    }
    return sum;
}

static fixed fcos(fixed x) {
    fixed x2 = fmul(x, x);
    fixed t = ONE, sum = ONE;
    for (int k = 1; k <= 4; k++) {
        t = -fmul(t, x2) / ((2 * k - 1) * (2 * k));
        sum += t;
    }
    return sum;
}

/* reduce to [0, PI/2], tracking the sign flips */
static void sincos(fixed x, fixed *sp, fixed *cp) {
    int negate = 0;
    x = x % TWO_PI;
    if (x < 0)
        x += TWO_PI;
    if (x > PI) {
        x -= PI;
        negate = !negate;
    }
    int flip_cos = 0;
    if (x > PI_HALF) {
        x = PI - x;
        flip_cos = 1;
    }
    fixed s = fsin(x), c = fcos(x);
    if (negate)
        s = -s;
    if (flip_cos)
        c = -c;
    *sp = s;
    *cp = c;
}

int main(void) {
    printf("sqrt table (Q16.16):\n");
    for (int i = 1; i <= 10; i++) {
        fixed r = fsqrt(itof(i));
        printf("sqrt(%2d) = ", i);
        fprint(r);
        /* a truncated sqrt squares back to within 2*sqrt(i) ulp */
        fixed err = fmul(r, r) - itof(i);
        if (err < 0)
            err = -err;
        printf(" %s\n", err <= 16 ? "ok" : "BAD");
    }

    printf("sin/cos table (degrees):\n");
    for (int d = 0; d <= 90; d += 15) {
        fixed x = (fixed)((long long)d * PI / 180);
        fixed s, c;
        sincos(x, &s, &c);
        printf("sin(%3d) = ", d);
        fprint(s);
        printf("  cos = ");
        fprint(c);
        /* sin^2 + cos^2 must be 1 within 3 ulp */
        fixed ss = fmul(s, s) + fmul(c, c) - ONE;
        if (ss < 0)
            ss = -ss;
        printf("  %s\n", ss <= 3 ? "ok" : "BAD");
    }

    /* compound growth: 1.05^20 in fixed point */
    fixed g = ONE;
    for (int i = 0; i < 20; i++)
        g = fmul(g, 68813); /* 1.05 = 65536 + 3277/65536 */
    printf("1.05^20 = ");
    fprint(g);
    putchar('\n');
    return 0;
}
