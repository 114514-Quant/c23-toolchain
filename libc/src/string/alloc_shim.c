/* alloc_shim.c — interim allocator for lean-c23 host-mode builds.
 *
 * Task W2-LIBC-STRING.  strdup()/strndup() in string.c allocate through
 * malloc(), which the allocator task (W2-LIBC-MALLOC, libc/src/malloc/)
 * will provide.  Until that module exists, a libc.a without any malloc
 * would leave strdup undefined and fail to link.  This file supplies a
 * minimal weak fallback: a bump allocator over a static arena with a
 * no-op free.  It is only compiled for host (clang) builds; c23cc never
 * sees it, so the final library always uses the real allocator.
 */

#if !defined(__c23cc__)

#include <stddef.h>

#define _SHIM_ALIGN 16u
#define _SHIM_HEAP (1u << 20)

static unsigned char shim_heap[_SHIM_HEAP]
    __attribute__((aligned(_SHIM_ALIGN)));
static size_t shim_used;

__attribute__((weak)) void *malloc(size_t n)
{
    size_t need = (n + (_SHIM_ALIGN - 1u)) & ~(size_t)(_SHIM_ALIGN - 1u);

    if (n == 0 || need > _SHIM_HEAP - shim_used)
        return NULL;
    {
        void *p = &shim_heap[shim_used];

        shim_used += need;
        return p;
    }
}

__attribute__((weak)) void free(void *p)
{
    (void)p;                    /* bump allocation: nothing to release */
}

#endif /* !__c23cc__ */
