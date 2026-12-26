// FEATURES: libc.stdlib.malloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* Large blocks (1 MiB .. 32 MiB) are writable at both ends. */
#include <stdlib.h>

int main(void)
{
    static const unsigned long sizes[] = { 1UL << 20, 16UL << 20, 32UL << 20 };
    for (int k = 0; k < 3; k++) {
        unsigned char *p = malloc(sizes[k]);
        if (!p)
            return 1;
        p[0] = 0xA5;
        p[sizes[k] / 2] = 0x5A;
        p[sizes[k] - 1] = 0xC3;
        if (p[0] != 0xA5 || p[sizes[k] / 2] != 0x5A || p[sizes[k] - 1] != 0xC3)
            return 2;
        free(p);
    }
    return 0;
}
