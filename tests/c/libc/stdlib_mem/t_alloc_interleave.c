// FEATURES: libc.stdlib.malloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* Freeing the middle block and allocating again leaves neighbours intact. */
#include <stdlib.h>

int main(void)
{
    unsigned char *a = malloc(32), *b = malloc(32), *c = malloc(32);
    if (!a || !b || !c)
        return 1;
    for (int i = 0; i < 32; i++) {
        a[i] = 'a';
        b[i] = 'b';
        c[i] = 'c';
    }
    free(b);
    unsigned char *d = malloc(64);
    if (!d)
        return 2;
    for (int i = 0; i < 64; i++)
        d[i] = 'd';
    for (int i = 0; i < 32; i++)
        if (a[i] != 'a' || c[i] != 'c')
            return 3;
    for (int i = 0; i < 64; i++)
        if (d[i] != 'd')
            return 4;
    free(a);
    free(d);
    free(c);
    return 0;
}
