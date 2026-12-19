// FEATURES: libc.stdlib.calloc libc.stdint.SIZE_MAX
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.3.2: when the product nmemb*size is not representable, calloc
 * fails (returns NULL) instead of truncating the product. */
#include <stdint.h>
#include <stdlib.h>

int main(void)
{
    if (calloc(SIZE_MAX / 2 + 1, 2) != NULL)
        return 1; /* 2*(2^63) overflows 64-bit size_t */
    if (calloc(SIZE_MAX, SIZE_MAX) != NULL)
        return 2;
    if (calloc(SIZE_MAX, 2) != NULL)
        return 3;
    if (calloc(2, SIZE_MAX) != NULL)
        return 4;
    /* a representable product still works after the failures */
    void *p = calloc(4, 8);
    if (!p)
        return 5;
    free(p);
    return 0;
}
