// FEATURES: libc.stdlib.qsort
// MODE: run
// EXIT: 0
// EXIT: 0
// ORACLE: any
/* qsort orders an int array both ascending and descending; the result is
 * a permutation of the input (sum preserved). */
#include <stdlib.h>

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static int cmp_desc(const void *a, const void *b)
{
    return cmp_int(b, a);
}

int main(void)
{
    int v[] = { 42, -7, 0, 19, -100, 63, 8, 8, -7, 255, -256, 1, 1000000, -999999 };
    int n = (int)(sizeof(v) / sizeof(v[0]));
    long sum = 0;
    for (int i = 0; i < n; i++)
        sum += v[i];
    qsort(v, (size_t)n, sizeof(v[0]), cmp_int);
    for (int i = 1; i < n; i++)
        if (v[i - 1] > v[i])
            return i;
    if (v[0] != -999999 || v[n - 1] != 1000000)
        return 100;
    long sum2 = 0;
    for (int i = 0; i < n; i++)
        sum2 += v[i];
    if (sum2 != sum)
        return 101; /* not a permutation */
    qsort(v, (size_t)n, sizeof(v[0]), cmp_desc);
    for (int i = 1; i < n; i++)
        if (v[i - 1] < v[i])
            return 200;
    if (v[0] != 1000000 || v[n - 1] != -999999)
        return 201;
    return 0;
}
