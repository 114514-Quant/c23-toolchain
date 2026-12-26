// FEATURES: libc.stdio.sscanf libc.stdlib.strtod libc.stdlib.strtold
// MODE: sscanf("%lf"/"%f"/"%Lf") must read the full longest matching prefix
// of a floating field (no 63-character cap) and the stored value must be
// the correctly rounded conversion of the whole field -- the same value
// strtod/strtold produce for the same string.  %n counts every consumed
// character.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

static char big[8200];

static uint64_t bits(double d) {
    union { double d; uint64_t u; } x;
    x.d = d;
    return x.u;
}
static void bitsl(long double l, unsigned long long *m, unsigned *se) {
    union { long double l; struct { unsigned long long m; unsigned short se; } x; } u;
    u.l = l;
    *m = u.x.m;
    *se = u.x.se;
}

/* "0." + ndig digits + tail */
static void make_dec(int ndig, const char *tail) {
    int i;
    big[0] = '0';
    big[1] = '.';
    for (i = 0; i < ndig; i++)
        big[2 + i] = (char)('1' + i % 9);
    big[2 + ndig] = 0;
    strcat(big, tail);
}

int main(void) {
    double d = -1.0, ref;
    char tail[8];
    float f = -1.0f, fref;
    long double ld;
    unsigned long long m, m2;
    unsigned se, se2;
    int n, r;

    /* 6000-digit decimal field, %lf, bit-exact vs strtod, %n counts all */
    make_dec(6000, "");
    if (sscanf(big, "%lf%n", &d, &n) != 1) return 1;
    if (bits(d) != bits(strtod(big, 0))) return 2;
    if (n != (int)strlen(big)) return 3;

    /* 1000-digit field with an exponent tail */
    make_dec(1000, "e-1000");
    if (sscanf(big, "%lf", &d) != 1) return 4;
    if (bits(d) != bits(strtod(big, 0))) return 5;

    /* %f (float) and %Lf (long double) on the same long field */
    make_dec(600, "");
    if (sscanf(big, "%f", &f) != 1) return 6;
    fref = strtof(big, 0);
    if (memcmp(&f, &fref, sizeof f) != 0) return 7;
    if (sscanf(big, "%Lf", &ld) != 1) return 8;
    bitsl(ld, &m, &se);
    bitsl(strtold(big, 0), &m2, &se2);
    if (se != se2 || m != m2) return 9;

    /* a long field followed by a second field */
    make_dec(500, " 42");
    r = sscanf(big, "%lf %d", &d, &n);
    if (r != 2 || n != 42) return 10;
    if (bits(d) != bits(strtod(big, 0))) return 11;

    /* width-limited conversion still works: %5lf takes exactly 5 chars
     * (%n records the count but is not itself counted in the return) */
    r = sscanf("123456", "%5lf%n", &d, &n);
    if (r != 1 || bits(d) != bits(12345.0) || n != 5) return 12;

    /* prefix "1e" is consumed whole (C23 7.23.6.2p9-10), value 1.0 */
    n = -1;
    r = sscanf("1e", "%lf%n", &d, &n);
    if (r != 1 || bits(d) != bits(1.0) || n != 2) return 13;
    r = sscanf("1e x", "%lf %s", &d, tail);
    if (r != 2 || bits(d) != bits(1.0) || tail[0] != 'x' || tail[1] != 0) return 14;

    /* "0x" with no hex digit: matching failure (glibc), nothing stored */
    d = -7.0;
    if (sscanf("0x", "%lf", &d) != 0 || d != -7.0) return 15;

    /* no digits at all: matching failure, target untouched */
    d = -7.0;
    if (sscanf(".", "%lf", &d) != 0 || d != -7.0) return 16;
    if (sscanf("-", "%lf", &d) != 0) return 17;

    /* trailing junk after a valid prefix: ".7" is left over */
    r = sscanf("1.5e3.7", "%lf", &d);
    if (r != 1 || bits(d) != bits(1500.0)) return 18;

    /* long hex field, bit-exact vs strtod */
    strcpy(big, "0x1.");
    for (n = 0; n < 1000; n++)
        big[4 + n] = (char)('a' + n % 6);
    big[1004] = 'p';
    big[1005] = '-';
    big[1006] = '4';
    big[1007] = 0;
    if (sscanf(big, "%lf", &d) != 1) return 19;
    if (bits(d) != bits(strtod(big, 0))) return 20;
    return 0;
}
