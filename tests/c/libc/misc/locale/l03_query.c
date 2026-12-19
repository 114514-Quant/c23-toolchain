// FEATURES: libc.locale.setlocale libc.locale.LC_ALL libc.locale.LC_NUMERIC
// EXIT: 0
// ORACLE: any
#include <locale.h>

static int streq(const char *a, const char *b) {
    while (*a && *a == *b) { a++; b++; }
    return *a == *b;
}

int main(void) {
    if (setlocale(LC_ALL, "C") == 0) return 1;
    char *q = setlocale(LC_ALL, 0);    /* NULL queries without changing */
    if (q == 0) return 2;
    if (!streq(q, "C")) return 3;
    q = setlocale(LC_NUMERIC, 0);
    if (q == 0) return 4;
    if (!streq(q, "C")) return 5;
    return 0;
}
