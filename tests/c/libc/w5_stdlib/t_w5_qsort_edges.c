// FEATURES: libc.stdlib.qsort
// MODE: run
// EXIT: 0
// ORACLE: any
/* qsort on degenerate sizes: 0, 1 and 2 elements, already-sorted,
 * reverse-sorted and all-equal arrays. */
#include <stdlib.h>

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

static int is_sorted(const int *v, int n)
{
    for (int i = 1; i < n; i++)
        if (v[i - 1] > v[i])
            return 0;
    return 1;
}

int main(void)
{
    int one[1] = { 42 };
    int two[2] = { 9, -3 };
    int sorted[8] = { 1, 2, 3, 4, 5, 6, 7, 8 };
    int rev[8] = { 8, 7, 6, 5, 4, 3, 2, 1 };
    int eq[6] = { 4, 4, 4, 4, 4, 4 };

    qsort(one, 0, sizeof(one[0]), cmp_int); /* zero elements: no-op */
    if (one[0] != 42)
        return 1;
    qsort(one, 1, sizeof(one[0]), cmp_int);
    if (one[0] != 42)
        return 2;
    qsort(two, 2, sizeof(two[0]), cmp_int);
    if (two[0] != -3 || two[1] != 9)
        return 3;
    qsort(sorted, 8, sizeof(sorted[0]), cmp_int);
    if (!is_sorted(sorted, 8) || sorted[0] != 1 || sorted[7] != 8)
        return 4;
    qsort(rev, 8, sizeof(rev[0]), cmp_int);
    if (!is_sorted(rev, 8))
        return 5;
    qsort(eq, 6, sizeof(eq[0]), cmp_int);
    if (!is_sorted(eq, 6))
        return 6;
    for (int i = 0; i < 6; i++)
        if (eq[i] != 4)
            return 7;
    return 0;
}
