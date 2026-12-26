// FEATURES: libc.stdio.sscanf libc.stdio.fscanf libc.stdio.fopen libc.stdio.fclose libc.stdio.fgetc libc.stdio.fprintf libc.stdio.remove
// MODE: run
// EXIT: 0
// C23 7.23.6.2p9-10: a floating conversion consumes its whole input item --
// the longest prefix of a matching sequence -- and pushes back at most one
// character, so a dangling exponent marker or hex prefix ("1e", "1e+",
// "0x1p") is read away entirely and the stored value is the conversion of
// the valid prefix.  "0x" with no hex digit is a matching failure (glibc
// behavior).  Expected values follow glibc.
#include <stdio.h>
#include <string.h>
#include <stdint.h>

static uint64_t bits(double d) {
    union { double d; uint64_t u; } x;
    x.d = d;
    return x.u;
}

/* stream row: write `in` to a file, fscanf it, then read the remainder
 * back with fgetc and compare */
static int stream_row(const char *in, int want_r, double want_v,
                      const char *rest) {
    FILE *f;
    double d = -9.0;
    int n = -1, r, c, i;

    f = fopen("conv2_08.dat", "w");
    if (f == NULL)
        return 1;
    if (fprintf(f, "%s", in) < 0)
        return 1;
    if (fclose(f) != 0)
        return 1;
    f = fopen("conv2_08.dat", "r");
    if (f == NULL)
        return 1;
    r = fscanf(f, "%lf%n", &d, &n);
    if (r != want_r)
        return 1;
    if (want_r == 1 && bits(d) != bits(want_v))
        return 1;
    if (want_r == 1 && n != (int)strlen(in) - (int)strlen(rest))
        return 1;
    for (i = 0; rest[i]; i++) {
        c = fgetc(f);
        if (c != (unsigned char)rest[i])
            return 1;
    }
    if (fgetc(f) != EOF)
        return 1;
    if (fclose(f) != 0)
        return 1;
    remove("conv2_08.dat");
    return 0;
}

int main(void) {
    double d;
    int n, r;
    char tail[8];

    /* 1ex: item "1e" consumed, value 1.0, "x" remains */
    d = -9.0;
    n = -1;
    if (sscanf("1ex", "%lf%n", &d, &n) != 1) return 1;
    if (bits(d) != bits(1.0) || n != 2) return 2;
    if (sscanf("1ex", "%lf %s", &d, tail) != 2 || tail[0] != 'x' ||
        tail[1] != 0) return 3;

    /* 1e+q: item "1e+" consumed, value 1.0, "q" remains */
    d = -9.0;
    if (sscanf("1e+q", "%lf%n", &d, &n) != 1) return 4;
    if (bits(d) != bits(1.0) || n != 3) return 5;
    if (sscanf("1e+q", "%lf %s", &d, tail) != 2 || tail[0] != 'q' ||
        tail[1] != 0) return 6;

    /* 0x1pz: item "0x1p" consumed, value 1.0, "z" remains */
    d = -9.0;
    if (sscanf("0x1pz", "%lf%n", &d, &n) != 1) return 7;
    if (bits(d) != bits(1.0) || n != 4) return 8;
    if (sscanf("0x1pz", "%lf %s", &d, tail) != 2 || tail[0] != 'z' ||
        tail[1] != 0) return 9;

    /* 0xg: matching failure (glibc); "0x" is consumed, "g" remains */
    d = -9.0;
    n = -1;
    if (sscanf("0xg", "%lf%n", &d, &n) != 0) return 10;
    if (d != -9.0 || n != -1) return 11;

    /* bare 0x: matching failure */
    if (sscanf("0x", "%lf", &d) != 0) return 12;

    /* %5lf on "1e": item "1e" consumed; a following %s finds nothing */
    d = 0.0;
    tail[0] = 'Z';
    if (sscanf("1e", "%5lf%15s", &d, tail) != 1) return 13;
    if (bits(d) != bits(1.0) || tail[0] != 'Z') return 14;

    /* stream versions of the same rows */
    if (stream_row("1ex", 1, 1.0, "x")) return 20;
    if (stream_row("1e+q", 1, 1.0, "q")) return 21;
    if (stream_row("0x1pz", 1, 1.0, "z")) return 22;
    if (stream_row("0xg", 0, 0.0, "g")) return 23;
    if (stream_row("0x", 0, 0.0, "")) return 24;
    return 0;
}
