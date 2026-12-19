// FEATURES: libc.inttypes.wcstoimax libc.inttypes.wcstoumax
// MODE: run
// EXIT: 0
// ORACLE: none
// C23 7.30.1.5: the wide strtoimax family accepts the same 0b/0B prefix for
// base 0 and base 2.
#include <inttypes.h>

int main(void) {
    wchar_t s1[] = L"0b101";
    wchar_t s2[] = L"-0B101";
    wchar_t s3[] = L"0b";
    wchar_t s4[] = L"0b2";
    wchar_t s5[] = L"0b101";
    wchar_t s6[] = L"0b101";
    wchar_t *e;

    if (wcstoimax(s1, &e, 0) != 5 || e != s1 + 5) return 1;
    if (wcstoimax(s2, &e, 2) != -5 || e != s2 + 6) return 2;
    if (wcstoimax(s3, &e, 0) != 0 || e != s3 + 1) return 3;
    if (wcstoimax(s4, &e, 0) != 0 || e != s4 + 1) return 4;
    if (wcstoimax(s5, &e, 16) != 0xb101 || e != s5 + 5) return 5;
    if (wcstoimax(s6, &e, 8) != 0 || e != s6 + 1) return 6;
    if (wcstoumax(L"0b11", (wchar_t **)0, 0) != 3) return 7;
    return 0;
}
