// FEATURES: libc.stdlib_posix.posix_memalign
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>
#include <errno.h>

int main(void) {
    void *p = NULL;
    if (posix_memalign(&p, 64, 100) != 0) return 1;
    if (p == NULL) return 2;
    if (((unsigned long)p & 63UL) != 0) return 3;
    free(p);

    if (posix_memalign(&p, 4096, 1) != 0) return 4;
    if (((unsigned long)p & 4095UL) != 0) return 5;
    free(p);

    /* invalid alignments */
    if (posix_memalign(&p, 3, 8) != EINVAL) return 6;
    if (posix_memalign(&p, 2, 8) != EINVAL) return 7;   /* < sizeof(void*) */
    if (posix_memalign(&p, 0, 8) != EINVAL) return 8;

    /* size 0: either NULL or a unique pointer, return 0 */
    if (posix_memalign(&p, 16, 0) != 0) return 9;
    free(p);
    return 0;
}
