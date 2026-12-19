// FEATURES: libc.stdlib.calloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* calloc must detect nmemb*size overflow and return NULL (C23 7.22.3.2). */
#include <stdlib.h>

int main(void)
{
    /* (2^63) * 2 wraps to 0 if computed naively */
    void *p = calloc((size_t)-1 / 2 + 1, 2);
    if (p != NULL) {
        free(p);
        return 1;
    }
    void *q = calloc((size_t)-1, (size_t)-1);
    if (q != NULL) {
        free(q);
        return 2;
    }
    void *r = calloc((size_t)-1 / 2 + 1, (size_t)-1 / 2 + 1);
    if (r != NULL) {
        free(r);
        return 3;
    }
    return 0;
}
