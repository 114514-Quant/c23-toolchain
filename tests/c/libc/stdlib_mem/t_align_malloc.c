// FEATURES: libc.stdlib.malloc libc.stdlib.free
// MODE: run
// EXIT: 0
// ORACLE: any
/* malloc results are aligned for max_align_t (16 bytes on this target). */
#include <stdlib.h>

int main(void)
{
    for (int i = 0; i < 64; i++) {
        void *p = malloc((unsigned long)(i * 13) + 1);
        if (!p)
            return 1;
        if (((unsigned long)p & 15UL) != 0)
            return 2;
        free(p);
    }
    return 0;
}
