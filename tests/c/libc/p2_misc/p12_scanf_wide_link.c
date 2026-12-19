// FEATURES: libc.wchar.swscanf libc.wchar.vswscanf libc.wchar.fwscanf
// MODE: run
// swscanf / vswscanf were also defined in scanf.c, so any program that used
// them together with the other wide scan functions failed to link with a
// duplicate symbol.  One translation unit now uses all of them.
#include <stdarg.h>
#include <stdio.h>
#include <wchar.h>

static int scan2(const wchar_t *fmt, ...) {
    va_list ap;
    int r;

    va_start(ap, fmt);
    r = vswscanf(fmt, L"%d %lf", ap);
    va_end(ap);
    return r;
}

int main(void) {
    int a = 0;
    double d = 0;
    wchar_t w[16] = {0};
    FILE *f;

    if (swscanf(L"42 2.5 hello", L"%d %lf %ls", &a, &d, w) != 3) return 1;
    if (a != 42 || d != 2.5) return 2;
    if (w[0] != L'h' || w[1] != L'e' || w[2] != L'l') return 3;
    if (scan2(L"7 1.25", &a, &d) != 2) return 4;
    if (a != 7 || d != 1.25) return 5;
    f = fopen("p12_wscan.dat", "w");
    if (!f) return 6;
    fwprintf(f, L"99 3.5\n");
    fclose(f);
    f = fopen("p12_wscan.dat", "r");
    if (!f) return 7;
    if (fwscanf(f, L"%d %lf", &a, &d) != 2) return 8;
    fclose(f);
    if (a != 99 || d != 3.5) return 9;
    remove("p12_wscan.dat");
    return 0;
}
