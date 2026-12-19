// FEATURES: libc.string.memmove
// ORACLE: any
#include <string.h>

int main(void) {
    char b[11] = "1234567890";
    const char *want = "1212345890";
    int i;

    /* destination starts after the source: overlapping forward copy */
    if (memmove(b + 2, b, 5) != b + 2) return 1;
    for (i = 0; i < 10; i++)
        if (b[i] != want[i]) return 2;
    if (b[10] != 0) return 3;                /* terminator untouched */
    return 0;
}
