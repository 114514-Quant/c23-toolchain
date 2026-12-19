// FEATURES: libc.inttypes.wcstoumax
// MODE: run
// EXIT: 0
#include <stddef.h>
#include <inttypes.h>

int main(void) {
    wchar_t *end = 0;
    if (wcstoumax(L"777", 0, 8) != 511) return 1;
    if (wcstoumax(L"18446744073709551615", 0, 10) != 18446744073709551615u) return 2;
    if (wcstoumax(L"  -1", 0, 10) != 18446744073709551615u) return 3;
    if (wcstoumax(L"ffff", &end, 16) != 65535u) return 4;
    if (end == 0 || *end != L'\0') return 5;
    return 0;
}
