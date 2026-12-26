// FEATURES: libc.string.strncpy
// ORACLE: any
#include <string.h>

int main(void) {
    char d[8] = "ZZZZZZZ";
    int i;

    /* source shorter than n: the remainder is zero-filled */
    strncpy(d, "ab", 5);
    if (d[0] != 'a' || d[1] != 'b') return 1;
    for (i = 2; i < 5; i++)
        if (d[i] != 0) return 2;
    if (d[5] != 'Z') return 3;               /* beyond n untouched */
    return 0;
}
