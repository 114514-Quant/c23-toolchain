// FEATURES: libc.stdlib.qsort
// MODE: run
// EXIT: 0
// ORACLE: any
/* Sorting strings lexicographically (unsigned char comparison). */
#include <stdlib.h>

static int scmp(const char *a, const char *b)
{
    const unsigned char *p = (const unsigned char *)a, *q = (const unsigned char *)b;
    while (*p && *p == *q) {
        p++;
        q++;
    }
    return (int)*p - (int)*q;
}

static int cmp_str(const void *a, const void *b)
{
    return scmp(*(const char *const *)a, *(const char *const *)b);
}

int main(void)
{
    const char *v[] = { "pear", "apple", "fig", "banana", "", "apple", "z", "Apple" };
    int n = (int)(sizeof(v) / sizeof(v[0]));
    qsort(v, (size_t)n, sizeof(v[0]), cmp_str);
    for (int i = 1; i < n; i++)
        if (scmp(v[i - 1], v[i]) > 0)
            return i;
    return 0;
}
