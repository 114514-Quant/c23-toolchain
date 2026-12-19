// FEATURES: libc.locale.setlocale libc.locale.LC_ALL
// EXIT: 0
// ORACLE: any
#include <locale.h>

static int streq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

int main(void) {
    char *r = setlocale(LC_ALL, "C");
    if (r == 0) return 1;
    if (!streq(r, "C")) return 2;
    return 0;
}
