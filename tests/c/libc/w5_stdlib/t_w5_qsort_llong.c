// FEATURES: libc.stdlib.qsort
// MODE: run
// EXIT: 0
// ORACLE: any
/* qsort orders long long values including extremes; the comparator avoids
 * overflow by comparing with relational operators only. */
#include <stdlib.h>

static int cmp_ll(const void *a, const void *b)
{
    long long x = *(const long long *)a, y = *(const long long *)b;
    return (x > y) - (x < y);
}

int main(void)
{
    long long v[] = { 0LL, -1LL, 1LL, 9223372036854775806LL, -9223372036854775807LL - 1,
                      42LL, -42LL, 9223372036854775806LL, 0LL };
    int n = (int)(sizeof(v) / sizeof(v[0]));
    qsort(v, (size_t)n, sizeof(v[0]), cmp_ll);
    for (int i = 1; i < n; i++)
        if (v[i - 1] > v[i])
            return i;
    if (v[0] != -9223372036854775807LL - 1)
        return 100; /* LLONG_MIN first */
    if (v[n - 1] != 9223372036854775806LL)
        return 101;
    return 0;
}
