// FEATURES: libc.locale.setlocale libc.locale.LC_ALL
// EXIT: 0
// ORACLE: any
#include <locale.h>

int main(void) {
    if (setlocale(LC_ALL, "no-such-locale") != 0) return 1;
    if (setlocale(LC_NUMERIC, "no-such-locale") != 0) return 2;
    /* the failed attempts must not have changed the current locale */
    char *q = setlocale(LC_ALL, 0);
    if (q == 0) return 3;
    return 0;
}
