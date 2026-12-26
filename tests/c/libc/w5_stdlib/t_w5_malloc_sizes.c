// FEATURES: libc.stdlib.malloc libc.stdlib.free
// MODE: run
// ORACLE: any
/* Allocation across size-class boundaries (small-slot limit, page size,
 * large mappings): every block is writable at both ends and freeable. */
#include <stdlib.h>

int main(void)
{
    size_t sizes[] = { 1, 2, 4080, 4081, 4096, 65536, 262144 };
    for (unsigned i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        unsigned char *p = malloc(sizes[i]);
        if (!p)
            return (int)i + 1;
        p[0] = (unsigned char)i;
        if (sizes[i] > 1) {
            p[sizes[i] - 1] = (unsigned char)(i + 100);
            if (p[sizes[i] - 1] != (unsigned char)(i + 100))
                return (int)i + 10;
        }
        if (p[0] != (unsigned char)i)
            return (int)i + 20;
        free(p);
    }
    return 0;
}
