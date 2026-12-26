// FEATURES: libc.stdlib_posix.reallocarray
// MODE: run
// EXIT: 0
// ORACLE: gcc
#define _DEFAULT_SOURCE 1 /* POSIX declarations in strict ISO modes */
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <stdint.h>

int main(void) {
    int *p = reallocarray(NULL, 10, sizeof(int));
    if (p == NULL) return 1;
    for (int i = 0; i < 10; i++) p[i] = i;
    int *q = reallocarray(p, 20, sizeof(int));
    if (q == NULL) return 2;
    for (int i = 0; i < 10; i++)
        if (q[i] != i) return 3;
    q[15] = 99;
    free(q);

    /* overflow: NULL + ENOMEM */
    errno = 0;
    void *bad = reallocarray(NULL, (size_t)-1, (size_t)-1);
    if (bad != NULL) return 4;
    if (errno != ENOMEM) return 5;

    /* zero elements: NULL or a unique pointer, both fine */
    void *z = reallocarray(NULL, 0, 8);
    free(z);
    return 0;
}
