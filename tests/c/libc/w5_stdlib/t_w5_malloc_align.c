// FEATURES: libc.stdlib.malloc libc.stdlib.free libc.stddef.max_align_t libc.stdint.uintptr_t
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.22.3.1: malloc returns a pointer suitably aligned for any object
 * with fundamental alignment, i.e. aligned to _Alignof(max_align_t). */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

int main(void)
{
    size_t a = _Alignof(max_align_t);
    if (a < sizeof(void *))
        return 1; /* max_align_t must at least align a pointer */
    size_t sizes[] = { 1, 8, 24, 100, 1000, 4080, 5000, 65536 };
    for (unsigned i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
        void *p = malloc(sizes[i]);
        if (!p)
            return 2;
        if (((uintptr_t)p & (a - 1)) != 0)
            return 3; /* not aligned to max_align_t */
        free(p);
    }
    return 0;
}
