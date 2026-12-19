// FEATURES: libc.stdlib.qsort
// MODE: run
// EXIT: 0
// ORACLE: any
/* qsort sorts an int array ascending. */
#include <stdlib.h>

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

int main(void)
{
    int v[] = { 42, -7, 0, 19, -100, 63, 8, 8, -7, 255, -256, 1 };
    int n = (int)(sizeof(v) / sizeof(v[0]));
    qsort(v, (size_t)n, sizeof(v[0]), cmp_int);
    for (int i = 1; i < n; i++)
        if (v[i - 1] > v[i])
            return i;
    return 0;
}
