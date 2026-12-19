// FEATURES: libc.stdlib.qsort libc.string.strcmp
// MODE: run
// EXIT: 0
// ORACLE: any
/* qsort orders an array of strings lexicographically via strcmp. */
#include <stdlib.h>
#include <string.h>

static int cmp_str(const void *a, const void *b)
{
    return strcmp(*(const char *const *)a, *(const char *const *)b);
}

int main(void)
{
    const char *v[] = { "pear", "apple", "fig", "banana", "apple",
                        "cherry", "date", "fig", "grape" };
    size_t n = sizeof(v) / sizeof(v[0]);
    qsort(v, n, sizeof(v[0]), cmp_str);
    for (size_t i = 1; i < n; i++)
        if (strcmp(v[i - 1], v[i]) > 0)
            return (int)i;
    if (strcmp(v[0], "apple") != 0)
        return 100;
    if (strcmp(v[n - 1], "pear") != 0)
        return 101;
    /* duplicates survive */
    if (strcmp(v[0], v[1]) != 0)
        return 102;
    return 0;
}
