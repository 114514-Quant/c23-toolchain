// FEATURES: libc.wchar.swscanf libc.stdlib.strtod
// MODE: run
// EXIT: 0
// swscanf("%lf") reads the full longest matching prefix of a wide floating
// field (no 63-character cap) and matches strtod on the same string; a
// dangling exponent marker stays in the input and %n counts every consumed
// character.
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <wchar.h>

static uint64_t bits(double d) {
    union { double d; uint64_t u; } x;
    x.d = d;
    return x.u;
}

int main(void) {
    wchar_t w[6200];
    char narrow[6200];
    double d = -1.0, ref;
    int i, n, r;

    /* 6000-digit wide decimal field, bit-exact vs strtod on the narrow copy */
    w[0] = L'0';
    w[1] = L'.';
    for (i = 0; i < 6000; i++)
        w[2 + i] = (wchar_t)('1' + i % 9);
    w[6002] = 0;
    for (i = 0; w[i]; i++)
        narrow[i] = (char)w[i];
    narrow[i] = 0;
    if (swscanf(w, L"%lf%n", &d, &n) != 1) return 1;
    if (bits(d) != bits(strtod(narrow, 0))) return 2;
    if (n != i) return 3;

    /* prefix "1e" is consumed whole; the next field starts after it */
    if (swscanf(L"1e", L"%lf", &d) != 1 || bits(d) != bits(1.0)) return 4;
    {
        wchar_t tail[8];
        if (swscanf(L"1e 2.5", L"%lf %ls", &d, tail) != 2) return 5;
        if (bits(d) != bits(1.0) || tail[0] != L'2' || tail[1] != L'.' ||
            tail[2] != L'5' || tail[3] != 0) return 6;
    }

    /* width-limited conversion still works (%n is not counted in the return) */
    r = swscanf(L"123456", L"%5lf%n", &d, &n);
    if (r != 1 || bits(d) != bits(12345.0) || n != 5) return 7;

    /* no digits: matching failure */
    d = -7.0;
    if (swscanf(L".", L"%lf", &d) != 0) return 8;
    if (d != -7.0) return 9;
    return 0;
}
