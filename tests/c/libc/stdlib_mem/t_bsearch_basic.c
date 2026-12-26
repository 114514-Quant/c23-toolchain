// FEATURES: libc.stdlib.bsearch libc.stdlib.qsort libc.stddef.NULL
// MODE: run
// EXIT: 0
// ORACLE: any
/* bsearch finds present keys (first, middle, last) and reports missing ones
 * as NULL; an empty array never matches. */
#include <stdlib.h>

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

int main(void)
{
    int v[] = { -100, -7, 0, 3, 19, 42, 63, 255 };
    int n = (int)(sizeof(v) / sizeof(v[0]));
    int keys[] = { -100, 3, 255, 19 };
    for (int k = 0; k < 4; k++) {
        int *p = bsearch(&keys[k], v, (size_t)n, sizeof(int), cmp_int);
        if (p == NULL)
            return 1 + k;
        if (*p != keys[k])
            return 5 + k;
    }
    int missing[] = { -101, 1, 20, 256, -1 };
    for (int k = 0; k < 5; k++)
        if (bsearch(&missing[k], v, (size_t)n, sizeof(int), cmp_int) != NULL)
            return 10 + k;
    if (bsearch(&keys[0], v, 0, sizeof(int), cmp_int) != NULL)
        return 20;
    return 0;
}
