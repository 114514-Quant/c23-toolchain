// FEATURES: libc.string.strncpy
// ORACLE: any
// C23 7.26.2.5: strncpy with n == 0 copies nothing.
#include <string.h>

int main(void) {
    char d[4] = "xyz";

    if (strncpy(d, "ab", 0) != d) return 1;
    if (d[0] != 'x' || d[1] != 'y' || d[2] != 'z') return 2;
    return 0;
}
