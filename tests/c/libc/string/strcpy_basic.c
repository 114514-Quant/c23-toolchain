// FEATURES: libc.string.strcpy
// ORACLE: any
#include <string.h>

int main(void) {
    char d[8];

    if (strcpy(d, "hi") != d) return 1;      /* returns dst */
    if (d[0] != 'h' || d[1] != 'i' || d[2] != 0) return 2;
    if (strcpy(d, "") != d) return 3;        /* empty source */
    if (d[0] != 0) return 4;
    return 0;
}
