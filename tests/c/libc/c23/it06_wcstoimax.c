// FEATURES: libc.inttypes.wcstoimax
// MODE: run
// EXIT: 0
#include <stddef.h>
#include <inttypes.h>

int main(void) {
    wchar_t *end = 0;
    if (wcstoimax(L"-123", 0, 10) != -123) return 1;
    if (wcstoimax(L"ff", &end, 16) != 255) return 2;
    if (end == 0 || *end != L'\0') return 3;
    if (wcstoimax(L"  42abc", &end, 10) != 42) return 4;
    if (end == 0 || *end != L'a') return 5;
    if (wcstoimax(L"0x10", 0, 0) != 16) return 6;
    return 0;
}
