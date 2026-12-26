// FEATURES: libc.stdlib.qsort
// MODE: run
// EXIT: 0
// ORACLE: any
/* Sorting 1000 pseudo-random ints yields a non-decreasing permutation
 * (checked by sum and xor). */
#include <stdlib.h>

static int cmp_int(const void *a, const void *b)
{
    int x = *(const int *)a, y = *(const int *)b;
    return (x > y) - (x < y);
}

int main(void)
{
    static int v[1000];
    unsigned long s = 12345;
    long sum = 0;
    unsigned int x = 0;
    for (int i = 0; i < 1000; i++) {
        s = s * 1103515245UL + 12345UL;
        v[i] = (int)((s >> 33) & 0x7FFFFFFFUL) - 500000;
        sum += v[i];
        x ^= (unsigned int)v[i];
    }
    qsort(v, 1000, sizeof(int), cmp_int);
    for (int i = 1; i < 1000; i++)
        if (v[i - 1] > v[i])
            return 1;
    long sum2 = 0;
    unsigned int x2 = 0;
    for (int i = 0; i < 1000; i++) {
        sum2 += v[i];
        x2 ^= (unsigned int)v[i];
    }
    if (sum != sum2 || x != x2)
        return 2;
    return 0;
}
