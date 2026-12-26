// FEATURES: libc.stdlib.realloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* realloc(NULL, n) behaves like malloc(n). */
#include <stdlib.h>

int main(void)
{
    unsigned char *p = realloc(NULL, 32);
    if (!p)
        return 1;
    for (int i = 0; i < 32; i++)
        p[i] = (unsigned char)(i + 9);
    for (int i = 0; i < 32; i++)
        if (p[i] != (unsigned char)(i + 9))
            return 2;
    free(p);
    return 0;
}
