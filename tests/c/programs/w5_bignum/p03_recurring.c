// p03_recurring.c -- decimal expansions of fractions with repetend detection.
//
// Long division of 1/n, remembering at which digit each remainder first
// appeared; when a remainder repeats, the digits in between form the
// repetend.  For prime n (n != 2, 5) the period must divide n-1, which
// the program checks.  Also expands 355/113 and 22/7.
//
// FEATURES: lang.prog.numeric lang.decl.array-declarator lang.init.array
// FEATURES: lang.expr.arith lang.expr.div-mod lang.expr.subscript
// FEATURES: lang.expr.compound-assign lang.stmt.for lang.stmt.while
// FEATURES: lang.stmt.if lang.stmt.return lang.func.definition
// FEATURES: lang.decl.static-local lang.expr.cast lang.stmt.break-continue
// MODE: run
// EXIT: 0
// ORACLE: any

#include <stdio.h>
#include <string.h>

#define MAXN 5000
#define MAXDIG 1200

static int pos[MAXN];      /* pos[r] = index of the digit emitted when the
                            * remainder first became r; -1 if unseen */
static char digits[MAXDIG];

/* Expand num/den (0 < num < den, den <= MAXN).  Returns the index where
 * the repetend starts, or -1 if the expansion terminates; fills digits
 * with the digit characters up to that point. */
static int expand(int num, int den, int *len, int *intpart) {
    *intpart = num / den;
    memset(pos, -1, sizeof pos);
    int r = num % den, n = 0;
    while (r != 0 && pos[r] < 0 && n < MAXDIG) {
        pos[r] = n;
        r *= 10;
        digits[n++] = (char)('0' + r / den);
        r %= den;
    }
    *len = n;
    return r == 0 ? -1 : pos[r];
}

static void report(int num, int den) {
    int len, ip, start = expand(num, den, &len, &ip);
    printf("%d/%d = %d.", num, den, ip);
    if (start < 0) {
        for (int i = 0; i < len; i++)
            putchar(digits[i]);
        printf(" terminates\n");
    } else {
        for (int i = 0; i < start; i++)
            putchar(digits[i]);
        putchar('(');
        for (int i = start; i < len; i++)
            putchar(digits[i]);
        printf(") period=%d\n", len - start);
    }
}

int main(void) {
    int ns[] = {2, 4, 8, 3, 6, 7, 12, 13, 97, 101, 461, 999, 1024, 4097};
    for (unsigned i = 0; i < sizeof ns / sizeof ns[0]; i++)
        report(1, ns[i]);
    report(355, 113);
    report(22, 7);

    /* Fermat check: for prime p not dividing 10, the period of 1/p
     * divides p-1. */
    int fermat_ok = 1;
    int ps[] = {7, 13, 97, 101, 461};
    for (unsigned i = 0; i < sizeof ps / sizeof ps[0]; i++) {
        int p = ps[i], len, ip, start = expand(1, p, &len, &ip);
        int period = len - start;
        int d = p - 1;
        while (d % period != 0)
            d += p - 1;     /* walk multiples of the period */
        if (d % (p - 1) != 0)
            fermat_ok = 0;
    }
    printf("fermat %s\n", fermat_ok ? "ok" : "MISMATCH");

    /* 1/7 has the famous six-digit repetend 142857; verify the cyclic
     * property 142857 * 5 = 714285. */
    int len7, ip7, start7 = expand(1, 7, &len7, &ip7);
    long v = 0;
    for (int i = start7; i < len7; i++)
        v = v * 10 + (digits[i] - '0');
    printf("142857*5=%ld cyclic %s\n", v * 5,
           v * 5 == 714285 ? "ok" : "MISMATCH");
    return 0;
}
