// FEATURES: libc.stdlib.bsearch
// MODE: run
// EXIT: 0
// ORACLE: any
/* bsearch finds present keys in a sorted int array and returns NULL for
 * absent ones; the result points inside the array. */
#include <stdlib.h>

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

int main(void)
{
    int v[] = { -100, -7, -1, 0, 3, 8, 8, 19, 42, 63, 255, 1000 };
    int n = (int)(sizeof(v) / sizeof(v[0]));
    int key;

    key = -100;
    int *hit = bsearch(&key, v, (size_t)n, sizeof(v[0]), cmp_int);
    if (!hit || *hit != -100)
        return 1;
    if (hit < v || hit >= v + n)
        return 2; /* result must point into the array */
    key = 63;
    hit = bsearch(&key, v, (size_t)n, sizeof(v[0]), cmp_int);
    if (!hit || *hit != 63)
        return 3;
    key = 8;
    hit = bsearch(&key, v, (size_t)n, sizeof(v[0]), cmp_int);
    if (!hit || *hit != 8)
        return 4; /* duplicates: any match is acceptable */
    key = 5;
    if (bsearch(&key, v, (size_t)n, sizeof(v[0]), cmp_int) != NULL)
        return 5; /* absent key must not be found */
    key = -999;
    if (bsearch(&key, v, (size_t)n, sizeof(v[0]), cmp_int) != NULL)
        return 6;
    key = 2000;
    if (bsearch(&key, v, (size_t)n, sizeof(v[0]), cmp_int) != NULL)
        return 7;
    return 0;
}
