// FEATURES: libc.string.memset
// ORACLE: any
#include <string.h>

int main(void) {
    int a[4] = {1, 2, 3, 4};
    unsigned char b[4] = {1, 2, 3, 4};
    int i;

    /* memset works on any object type */
    memset(a, 0, sizeof a);
    for (i = 0; i < 4; i++)
        if (a[i] != 0) return 1;
    /* the fill byte is (unsigned char)c */
    memset(b, 0xFF, sizeof b);
    for (i = 0; i < 4; i++)
        if (b[i] != 0xFF) return 2;
    return 0;
}
