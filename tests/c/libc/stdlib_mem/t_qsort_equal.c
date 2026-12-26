// FEATURES: libc.stdlib.qsort
// MODE: run
// EXIT: 0
// ORACLE: any
/* Sorting an array of equal elements leaves it unchanged. */
#include <stdlib.h>

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

int main(void)
{
    int v[64];
    for (int i = 0; i < 64; i++)
        v[i] = 7;
    qsort(v, 64, sizeof(int), cmp_int);
    for (int i = 0; i < 64; i++)
        if (v[i] != 7)
            return 1;
    return 0;
}
