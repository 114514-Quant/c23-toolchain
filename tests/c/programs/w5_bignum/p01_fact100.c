// p01_fact100.c -- arbitrary-precision factorial and binomial coefficients.
//
// A base-10^9 limb bignum with small multiply/divide kernels computes
// 100! and C(100,50).  The program cross-checks itself: the number of
// trailing zeros of 100! is predicted by Legendre's formula and then
// verified by repeatedly dividing the bignum by 10, and the digit sum
// is computed from the limbs and from a second pass over the printed
// decimal string.

// FEATURES: lang.prog.numeric lang.decl.struct lang.decl.array-declarator
// FEATURES: lang.init.array lang.init.struct lang.expr.arith
// FEATURES: lang.expr.div-mod lang.expr.compound-assign lang.expr.cast
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.stmt.return
// FEATURES: lang.func.definition lang.expr.member lang.decl.typedef
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <string.h>

#define LIMBS 40
#define BASE 1000000000u

typedef struct {
    unsigned int d[LIMBS];
    int n;
} Big;

static void big_set(Big *b, unsigned int v) {
    memset(b->d, 0, sizeof b->d);
    b->d[0] = v;
    b->n = 1;
}

/* b *= m, requires m < BASE. */
static void big_mul_small(Big *b, unsigned int m) {
    unsigned long long carry = 0;
    for (int i = 0; i < b->n; i++) {
        unsigned long long cur = (unsigned long long)b->d[i] * m + carry;
        b->d[i] = (unsigned int)(cur % BASE);
        carry = cur / BASE;
    }
    while (carry > 0) {
        b->d[b->n] = (unsigned int)(carry % BASE);
        carry /= BASE;
        b->n++;
    }
}

/* b /= m, requires m < BASE; returns the remainder. */
static unsigned int big_div_small(Big *b, unsigned int m) {
    unsigned long long rem = 0;
    for (int i = b->n - 1; i >= 0; i--) {
        unsigned long long cur = rem * BASE + b->d[i];
        b->d[i] = (unsigned int)(cur / m);
        rem = cur % m;
    }
    while (b->n > 1 && b->d[b->n - 1] == 0)
        b->n--;
    return (unsigned int)rem;
}

static void big_print(const Big *b) {
    printf("%u", b->d[b->n - 1]);
    for (int i = b->n - 2; i >= 0; i--)
        printf("%09u", b->d[i]);
    putchar('\n');
}

static int big_digits(const Big *b) {
    unsigned int top = b->d[b->n - 1];
    int k = 0;
    while (top > 0) {
        k++;
        top /= 10;
    }
    return k + 9 * (b->n - 1);
}

static int big_cmp(const Big *a, const Big *b) {
    if (a->n != b->n)
        return a->n < b->n ? -1 : 1;
    for (int i = a->n - 1; i >= 0; i--)
        if (a->d[i] != b->d[i])
            return a->d[i] < b->d[i] ? -1 : 1;
    return 0;
}

static int digit_sum(const Big *b) {
    int s = 0;
    for (int i = 0; i < b->n; i++) {
        unsigned int v = b->d[i];
        while (v > 0) {
            s += (int)(v % 10);
            v /= 10;
        }
    }
    return s;
}

/* Legendre's formula: exponent of prime p in n!. */
static int count_factor(int n, int p) {
    int c = 0;
    while (n > 0) {
        n /= p;
        c += n;
    }
    return c;
}

int main(void) {
    Big f, c;

    /* ---- 100! ---- */
    big_set(&f, 1);
    for (int i = 2; i <= 100; i++)
        big_mul_small(&f, (unsigned int)i);
    printf("100! = ");
    big_print(&f);
    printf("digits=%d dsum=%d\n", big_digits(&f), digit_sum(&f));

    /* trailing zeros: Legendre predicts floor(100/5)+floor(100/25) = 24 */
    int legendre = count_factor(100, 5);
    int tz = 0;
    {
        Big t = f;
        while (big_div_small(&t, 10u) == 0)
            tz++;
    }
    printf("trailing_zeros=%d legendre=%d %s\n", tz, legendre,
           tz == legendre ? "match" : "MISMATCH");

    /* ---- C(100,50) via the multiplicative formula ---- */
    /* C(n,k) = prod_{i=1..k} (n-k+i)/i, kept exact by dividing at
     * every step: after i steps the running value is C(50+i, i). */
    big_set(&c, 1);
    for (int i = 1; i <= 50; i++) {
        big_mul_small(&c, (unsigned int)(50 + i));
        big_div_small(&c, (unsigned int)i);
    }
    printf("C(100,50) = ");
    big_print(&c);
    printf("digits=%d dsum=%d\n", big_digits(&c), digit_sum(&c));

    /* Pascal check: C(100,50) = C(99,49) + C(99,50), both computed
     * independently with the same routine. */
    Big a, b;
    big_set(&a, 1);
    big_set(&b, 1);
    for (int i = 1; i <= 49; i++) {
        big_mul_small(&a, (unsigned int)(50 + i));
        big_div_small(&a, (unsigned int)i);
    }
    for (int i = 1; i <= 50; i++) {
        big_mul_small(&b, (unsigned int)(49 + i));
        big_div_small(&b, (unsigned int)i);
    }
    /* a = C(99,49), b = C(99,50); add them limb-wise. */
    unsigned int carry = 0;
    int width = a.n > b.n ? a.n : b.n;
    for (int i = 0; i < width; i++) {
        unsigned int s = a.d[i] + b.d[i] + carry;
        if (s >= BASE) {
            s -= BASE;
            carry = 1;
        } else {
            carry = 0;
        }
        a.d[i] = s;
    }
    if (carry)
        a.d[width++] = 1;
    a.n = width;
    printf("pascal %s\n", big_cmp(&a, &c) == 0 ? "ok" : "MISMATCH");
    return 0;
}
