// FEATURES: libc.string.memccpy
// ORACLE: any
// C23 7.26.1.2: memccpy with n == 0 returns NULL and copies nothing.
#include <string.h>

int main(void) {
    char d[8] = "xxxxxxxx";

    if (memccpy(d, "abc", 'b', 0) != NULL) return 1;
    if (d[0] != 'x') return 2;               /* nothing copied */
    return 0;
}
