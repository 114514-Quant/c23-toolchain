// FEATURES: libc.stdlib.qsort
// MODE: run
// EXIT: 0
// ORACLE: any
/* A descending comparator yields a descending order. */
#include <stdlib.h>

static int cmp_desc(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (y > x) - (y < x);
}

int main(void)
{
    int v[] = { 5, 3, 9, 1, 7, 2, 8, 6, 4, 0 };
    int n = (int)(sizeof(v) / sizeof(v[0]));
    qsort(v, (size_t)n, sizeof(v[0]), cmp_desc);
    for (int i = 1; i < n; i++)
        if (v[i - 1] < v[i])
            return i;
    return 0;
}
