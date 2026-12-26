// FEATURES: libc.string.memmove
// ORACLE: any
#include <string.h>

int main(void) {
    char b[11] = "1234567890";
    const char *want = "3456767890";
    int i;

    /* destination starts before the source: overlapping backward copy */
    if (memmove(b, b + 2, 5) != b) return 1;
    for (i = 0; i < 10; i++)
        if (b[i] != want[i]) return 2;
    if (b[10] != 0) return 3;
    return 0;
}
