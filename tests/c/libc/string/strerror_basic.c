// FEATURES: libc.string.strerror
// ORACLE: any
#include <string.h>

int main(void) {
    const char *m;

    /* strerror returns a non-null, non-empty message for valid errnums */
    m = strerror(0);
    if (m == NULL) return 1;
    if (m[0] == 0) return 2;
    m = strerror(1);
    if (m == NULL) return 3;
    if (m[0] == 0) return 4;
    m = strerror(2);
    if (m == NULL) return 5;
    if (m[0] == 0) return 6;
    m = strerror(3);
    if (m == NULL) return 7;
    if (m[0] == 0) return 8;
    m = strerror(4);
    if (m == NULL) return 9;
    if (m[0] == 0) return 10;
    return 0;
}
