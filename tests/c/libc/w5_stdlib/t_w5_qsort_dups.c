// FEATURES: libc.stdlib.qsort
// MODE: run
// EXIT: 0
// ORACLE: any
/* qsort keeps duplicate keys: the sorted output is non-decreasing and the
 * multiset of values is preserved (per-value occurrence counts match). */
#include <stdlib.h>

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

int main(void)
{
    int v[] = { 5, 1, 5, 9, 1, 5, 9, 9, 9, 1, 3, 3, 5, 5, 1, 3, 1 };
    int n = (int)(sizeof(v) / sizeof(v[0]));
    int vals[4] = { 1, 3, 5, 9 };
    int before[4] = { 0 }, after[4] = { 0 };
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 4; k++)
            if (v[i] == vals[k])
                before[k]++;
    qsort(v, (size_t)n, sizeof(v[0]), cmp_int);
    for (int i = 1; i < n; i++)
        if (v[i - 1] > v[i])
            return 1;
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 4; k++)
            if (v[i] == vals[k])
                after[k]++;
    for (int k = 0; k < 4; k++)
        if (before[k] != after[k])
            return 10 + k; /* occurrences of a value changed */
    return 0;
}
