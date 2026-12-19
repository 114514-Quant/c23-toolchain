// FEATURES: libc.stdlib.qsort
// MODE: run
// EXIT: 0
// ORACLE: any
/* Sorting an array of structs by a key field. */
#include <stdlib.h>

typedef struct {
    int key;
    int tag;
} S;

static int cmp_key(const void *a, const void *b)
{
    int x = ((const S *)a)->key, y = ((const S *)b)->key;
    return (x > y) - (x < y);
}

int main(void)
{
    S v[32];
    for (int i = 0; i < 32; i++) {
        v[i].key = (i * 17) % 32;
        v[i].tag = i;
    }
    qsort(v, 32, sizeof(S), cmp_key);
    for (int i = 1; i < 32; i++)
        if (v[i - 1].key > v[i].key)
            return 1;
    /* tags of equal keys may be in any order, but the multiset of tags is
       preserved: sum of all tags is invariant */
    long sum = 0;
    for (int i = 0; i < 32; i++)
        sum += v[i].tag;
    if (sum != 32L * 31 / 2)
        return 2;
    return 0;
}
