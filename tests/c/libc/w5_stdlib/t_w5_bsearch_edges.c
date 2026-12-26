// FEATURES: libc.stdlib.bsearch
// MODE: run
// EXIT: 0
// ORACLE: any
/* bsearch on degenerate inputs: zero elements yields NULL, a single
 * element array hits or misses, first and last elements are found. */
#include <stdlib.h>

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

int main(void)
{
    int one[1] = { 42 };
    int key = 42;
    int *hit = bsearch(&key, one, 0, sizeof(one[0]), cmp_int);
    if (hit != NULL)
        return 1; /* zero elements: nothing to find */
    hit = bsearch(&key, one, 1, sizeof(one[0]), cmp_int);
    if (!hit || *hit != 42)
        return 2;
    key = 41;
    if (bsearch(&key, one, 1, sizeof(one[0]), cmp_int) != NULL)
        return 3;
    int v[5] = { 2, 4, 6, 8, 10 };
    key = 2;
    hit = bsearch(&key, v, 5, sizeof(v[0]), cmp_int);
    if (!hit || *hit != 2)
        return 4; /* first element */
    key = 10;
    hit = bsearch(&key, v, 5, sizeof(v[0]), cmp_int);
    if (!hit || *hit != 10)
        return 5; /* last element */
    key = 1;
    if (bsearch(&key, v, 5, sizeof(v[0]), cmp_int) != NULL)
        return 6;
    return 0;
}
