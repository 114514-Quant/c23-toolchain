// FEATURES: libc.string.strxfrm libc.string.strcoll
// ORACLE: any
#include <string.h>

int main(void) {
    char x[32];
    char y[32];
    const char *a = "apple";
    const char *b = "banana";
    int c1, c2;

    /* the defining property: strcmp of the transformed strings has the
       same sign as strcoll of the originals */
    if (strxfrm(x, a, sizeof x) != strlen(a)) return 1;
    if (strxfrm(y, b, sizeof y) != strlen(b)) return 2;
    c1 = strcmp(x, y);
    c2 = strcoll(a, b);
    if ((c1 < 0) != (c2 < 0)) return 3;
    if ((c1 == 0) != (c2 == 0)) return 4;
    if ((c1 > 0) != (c2 > 0)) return 5;
    return 0;
}
