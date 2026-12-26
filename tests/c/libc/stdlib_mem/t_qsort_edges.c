// FEATURES: libc.stdlib.qsort
// MODE: run
// EXIT: 0
// ORACLE: any
/* qsort with zero or one element must not crash or change anything. */
#include <stdlib.h>

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

int main(void)
{
    int empty[1] = { 123 };
    qsort(empty, 0, sizeof(int), cmp_int);
    if (empty[0] != 123)
        return 1;
    int one[1] = { 77 };
    qsort(one, 1, sizeof(int), cmp_int);
    if (one[0] != 77)
        return 2;
    return 0;
}
