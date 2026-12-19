// FEATURES: libc.string.strcat
// ORACLE: any
#include <string.h>

int main(void) {
    char b[16] = "foo";

    if (strcat(b, "bar") != b) return 1;     /* returns dst */
    if (b[0] != 'f' || b[3] != 'b' || b[5] != 'r' || b[6] != 0) return 2;
    if (strcat(b, "") != b) return 3;        /* empty append */
    if (b[6] != 0 || b[7] != 0) return 4;
    return 0;
}
