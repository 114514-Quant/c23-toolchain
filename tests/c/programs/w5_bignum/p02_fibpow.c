// p02_fibpow.c -- bignum Fibonacci, powers of two, Cassini's identity.
//
// Full bignum arithmetic (add, compare, subtract, schoolbook multiply)
// on base-10^9 limbs.  The program computes F(500) and 2^1000, then
// verifies Cassini's identity F(n-1)*F(n+1) - F(n)^2 = (-1)^n for
// n = 2..40 with the bignum multiplier, and cross-checks F(500) mod p
// against an independent 64-bit iterative computation.

// FEATURES: lang.prog.numeric lang.decl.struct lang.decl.array-declarator
// FEATURES: lang.init.array lang.init.zero-fill lang.expr.arith
// FEATURES: lang.expr.div-mod lang.expr.compound-assign lang.expr.cast
// FEATURES: lang.stmt.for lang.stmt.while lang.stmt.if lang.stmt.return
// FEATURES: lang.func.definition lang.func.recursion lang.expr.member
// FEATURES: lang.decl.typedef lang.expr.conditional
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <string.h>

#define LIMBS 64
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

static void big_copy(Big *dst, const Big *src) {
    memcpy(dst->d, src->d, sizeof dst->d);
    dst->n = src->n;
}

/* b *= m, requires m < BASE */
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

static int big_cmp(const Big *a, const Big *b) {
    if (a->n != b->n)
        return a->n < b->n ? -1 : 1;
    for (int i = a->n - 1; i >= 0; i--)
        if (a->d[i] != b->d[i])
            return a->d[i] < b->d[i] ? -1 : 1;
    return 0;
}

/* out = a + b */
static void big_add(const Big *a, const Big *b, Big *out) {
    int width = a->n > b->n ? a->n : b->n;
    unsigned int carry = 0;
    for (int i = 0; i < width; i++) {
        unsigned int s = a->d[i] + b->d[i] + carry;
        if (s >= BASE) {
            s -= BASE;
            carry = 1;
        } else {
            carry = 0;
        }
        out->d[i] = s;
    }
    if (carry)
        out->d[width++] = 1;
    out->n = width;
}

/* out = a - b, requires a >= b */
static void big_sub(const Big *a, const Big *b, Big *out) {
    long long borrow = 0;
    for (int i = 0; i < a->n; i++) {
        long long cur = (long long)a->d[i] - borrow -
                        (i < b->n ? (long long)b->d[i] : 0);
        if (cur < 0) {
            cur += BASE;
            borrow = 1;
        } else {
            borrow = 0;
        }
        out->d[i] = (unsigned int)cur;
    }
    out->n = a->n;
    while (out->n > 1 && out->d[out->n - 1] == 0)
        out->n--;
}

/* out = a * b, schoolbook; out must not alias a or b */
static void big_mul(const Big *a, const Big *b, Big *out) {
    memset(out->d, 0, (size_t)(a->n + b->n) * sizeof out->d[0]);
    for (int i = 0; i < a->n; i++) {
        unsigned long long carry = 0;
        for (int j = 0; j < b->n; j++) {
            unsigned long long cur =
                out->d[i + j] + (unsigned long long)a->d[i] * b->d[j] + carry;
            out->d[i + j] = (unsigned int)(cur % BASE);
            carry = cur / BASE;
        }
        int k = i + b->n;
        while (carry > 0) {
            unsigned long long cur = out->d[k] + carry;
            out->d[k] = (unsigned int)(cur % BASE);
            carry = cur / BASE;
            k++;
        }
    }
    out->n = a->n + b->n;
    while (out->n > 1 && out->d[out->n - 1] == 0)
        out->n--;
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

static int big_dsum(const Big *b) {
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

/* value of b mod p, computed limb-wise (Horner in BASE) */
static unsigned long long big_mod(const Big *b, unsigned long long p) {
    unsigned long long r = 0;
    for (int i = b->n - 1; i >= 0; i--)
        r = (r * BASE + b->d[i]) % p;
    return r;
}

int main(void) {
    /* F[0..501] as bignums; F(500) has 105 digits, 12 limbs. */
    static Big fib[502];
    big_set(&fib[0], 0);
    big_set(&fib[1], 1);
    for (int i = 2; i <= 501; i++)
        big_add(&fib[i - 2], &fib[i - 1], &fib[i]);

    printf("F(500) = ");
    big_print(&fib[500]);
    printf("digits=%d dsum=%d\n", big_digits(&fib[500]),
           big_dsum(&fib[500]));

    /* independent modular cross-check of the whole table */
    const unsigned long long P = 1000000007ull;
    unsigned long long a = 0, b = 1;
    for (int i = 2; i <= 500; i++) {
        unsigned long long t = (a + b) % P;
        a = b;
        b = t;
    }
    printf("mod check %s\n",
           big_mod(&fib[500], P) == b ? "ok" : "MISMATCH");

    /* Cassini: F(n-1)*F(n+1) - F(n)^2 = (-1)^n for n = 2..40 */
    int cassini_ok = 1;
    Big one;
    big_set(&one, 1);
    Big t, u, diff;
    for (int n = 2; n <= 40; n++) {
        big_mul(&fib[n - 1], &fib[n + 1], &t);
        big_mul(&fib[n], &fib[n], &u);
        int c = big_cmp(&t, &u);
        if (n % 2 == 0) {
            /* t - u must be 1 */
            if (c <= 0)
                cassini_ok = 0;
            else {
                big_sub(&t, &u, &diff);
                if (big_cmp(&diff, &one) != 0)
                    cassini_ok = 0;
            }
        } else {
            /* u - t must be 1 */
            if (c >= 0)
                cassini_ok = 0;
            else {
                big_sub(&u, &t, &diff);
                if (big_cmp(&diff, &one) != 0)
                    cassini_ok = 0;
            }
        }
    }
    printf("cassini[2..40] %s\n", cassini_ok ? "ok" : "MISMATCH");

    /* 2^1000 by repeated doubling */
    Big p2;
    big_set(&p2, 1);
    for (int i = 0; i < 1000; i++)
        big_mul_small(&p2, 2u);
    printf("2^1000 = ");
    big_print(&p2);
    printf("digits=%d dsum=%d\n", big_digits(&p2), big_dsum(&p2));

    /* 2^1000 = (2^500)^2, computed by squaring, must agree */
    Big half;
    big_set(&half, 1);
    for (int i = 0; i < 500; i++)
        big_mul_small(&half, 2u);
    Big sq;
    big_mul(&half, &half, &sq);
    printf("square check %s\n", big_cmp(&sq, &p2) == 0 ? "ok" : "MISMATCH");
    return 0;
}
