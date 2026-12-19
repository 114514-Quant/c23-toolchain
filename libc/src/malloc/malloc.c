/*
 * malloc.c — C23 memory management (7.22.3): malloc, calloc, realloc, free,
 * free_sized, free_aligned_sized, aligned_alloc, memalignment.
 *
 * Design (x86_64 Linux, single-threaded core, thread-safe since
 * PH2-LIBC-REENTRANT):
 *   * Small blocks (user size <= 4080) come from 64 KiB slabs obtained from
 *     the kernel (mmap, brk fallback).  Each slab is carved into fixed-size
 *     slots of one size class; free slots of a class form a singly linked
 *     free list (the next pointer lives in the slot's first 8 bytes).
 *   * Large blocks are mapped directly (one mapping per block) and returned
 *     to the kernel with munmap on free.
 *   * Every block carries a 16-byte header immediately before the user
 *     pointer:
 *         size  user size in bytes
 *         off   0            -> small slab slot (slot starts at user-16)
 *               otherwise    -> large block, user - off = mapping base
 *     For a large block `off` is at least 16 and is a multiple of the
 *     requested alignment (the mapping base is page aligned), so the
 *     guaranteed alignment of the user pointer is `off & -off`.
 *   * memalignment reports the alignment of the pointer value itself,
 *     which is exact for every block this allocator hands out and works
 *     for arbitrary pointers.
 *
 * Thread safety: every public entry point takes one static pthread mutex
 * around the whole operation (the *_u helpers are the unlocked cores).
 * The whole free-list/mapping state is protected by that one lock; no
 * allocator state is ever touched outside it, so concurrent malloc/free
 * from many threads is safe.  The lock is taken unconditionally — the
 * contract's suggestion to skip it while `__c23_threads_started == 0` is
 * not safe here, because pthread_create increments that counter only AFTER
 * the clone (libc/src/thread/core/pthread_create.c), so a newborn thread
 * can run user code that allocates before the counter becomes visible and
 * race the parent's allocator.  One uncontended `lock cmpxchg` per call is
 * the price of removing that window.
 *
 * Kernel interface: the LOCKED contract libc/src/internal/syscall.h
 * (implemented in libc/arch/x86_64/syscall.s by the libc start task).
 * C23 only, no builtins beyond docs/DESIGN.md §3, no inline assembly.
 */
#include <pthread.h>
#include <stddef.h>
#include <stdint.h>
#include "../internal/syscall.h"

#define PAGE 4096UL
#define SLAB (64UL * PAGE)   /* slab size for small allocations */
#define SMALL_MAX (PAGE - 16UL)  /* largest user size served from slabs */
#define NBINS 256              /* slot sizes 16..4096 step 16 */

/* mmap(2) constants for x86-64 Linux. */
#define PROT_READ_WRITE 0x3L
#define MAP_PRIVATE_ANON 0x22L   /* MAP_PRIVATE | MAP_ANONYMOUS */

typedef struct {
    size_t size;   /* user size */
    size_t off;    /* 0 = slab slot, else user - mapping base */
} hdr_t;

/* Free lists per slot size: index = slot_size/16 - 1. */
static void *bins[NBINS];

/* The allocator lock (all-zero = unlocked PTHREAD_MUTEX_NORMAL). */
static pthread_mutex_t mem_lock = PTHREAD_MUTEX_INITIALIZER;

static size_t round_up(size_t n, size_t a)
{
    return (n + a - 1) & ~(a - 1);
}

/* Raw kernel result: -errno in [-4095,-1] on failure. */
static int sys_failed(long r)
{
    return (unsigned long)r > (unsigned long)-4096L;
}

/* Get `len` (already page rounded by callers) bytes from the kernel:
 * anonymous mmap, falling back to the program break. */
static void *os_mem(size_t len)
{
    long r = __syscall6(SYS_mmap, 0, (long)len, PROT_READ_WRITE,
                        MAP_PRIVATE_ANON, -1, 0);
    if (!sys_failed(r))
        return (void *)r;
    /* brk fallback: extend the break by a page-rounded amount. */
    unsigned long cur = (unsigned long)__syscall1(SYS_brk, 0);
    if (cur == 0)
        return NULL;
    unsigned long base = (cur + PAGE - 1) & ~(PAGE - 1);
    unsigned long end = base + round_up(len, PAGE);
    if (end < base) /* address space exhausted */
        return NULL;
    if ((unsigned long)__syscall1(SYS_brk, (long)end) < end)
        return NULL;
    return (void *)base;
}

/* Carve a fresh slab for slot size `slot` (32..4096, multiple of 16). */
static int grow_bin(size_t slot)
{
    unsigned char *slab = os_mem(SLAB);
    if (!slab)
        return 0;
    size_t idx = slot / 16 - 1;
    size_t n = SLAB / slot;
    for (size_t i = 0; i < n; i++) {
        void *s = slab + i * slot;
        *(void **)s = bins[idx];
        bins[idx] = s;
    }
    return 1;
}

/* Allocate a block of `size` user bytes with at least `align` alignment
 * (align is 16 or a power of two > 16).  Large path: one mapping per block. */
static void *large_alloc(size_t size, size_t align)
{
    size_t slack = (align > 16) ? align : 16;
    size_t len = round_up(16 + size + slack, PAGE);
    unsigned char *base = os_mem(len);
    if (!base)
        return NULL;
    unsigned char *p = (unsigned char *)(((uintptr_t)base + 16 + align - 1)
                                         & ~(uintptr_t)(align - 1));
    hdr_t *h = (hdr_t *)(p - 16);
    h->size = size;
    h->off = (size_t)(p - base);
    return p;
}

/* Unlocked cores: caller holds mem_lock (or is otherwise exclusive). */
static void *malloc_u(size_t size)
{
    if (size == 0)
        size = 1;
    if (size > SMALL_MAX)
        return large_alloc(size, 16);
    size_t slot = round_up(size + 16, 16);
    size_t idx = slot / 16 - 1;
    if (!bins[idx] && !grow_bin(slot))
        return NULL;
    void *s = bins[idx];
    bins[idx] = *(void **)s;
    hdr_t *h = (hdr_t *)s;
    h->size = size;
    h->off = 0;
    return (unsigned char *)s + 16;
}

static void free_u(void *ptr)
{
    if (!ptr)
        return;
    hdr_t *h = (hdr_t *)((unsigned char *)ptr - 16);
    if (h->off == 0) {
        /* small block: back onto its size class free list */
        size_t slot = round_up(h->size + 16, 16);
        size_t idx = slot / 16 - 1;
        *(void **)h = bins[idx];
        bins[idx] = h;
    } else {
        /* large block: return the whole mapping to the kernel */
        unsigned char *base = (unsigned char *)ptr - h->off;
        __syscall2(SYS_munmap, (long)base, (long)round_up(h->off + h->size, PAGE));
    }
}

void *malloc(size_t size)
{
    pthread_mutex_lock(&mem_lock);
    void *p = malloc_u(size);
    pthread_mutex_unlock(&mem_lock);
    return p;
}

void *calloc(size_t nmemb, size_t size)
{
    size_t total;
    if (__builtin_mul_overflow(nmemb, size, &total))
        return NULL;
    unsigned char *p = malloc(total);
    if (!p)
        return NULL;
    for (size_t i = 0; i < total; i++)
        p[i] = 0;
    return p;
}

void *aligned_alloc(size_t alignment, size_t size)
{
    if (alignment == 0 || (alignment & (alignment - 1)) != 0)
        return NULL;   /* C23: alignment must be a power of two */
    if (size <= SMALL_MAX && alignment <= 16)
        return malloc(size);
    pthread_mutex_lock(&mem_lock);
    void *p = large_alloc(size, alignment);
    pthread_mutex_unlock(&mem_lock);
    return p;
}

void free(void *ptr)
{
    if (!ptr)
        return;
    pthread_mutex_lock(&mem_lock);
    free_u(ptr);
    pthread_mutex_unlock(&mem_lock);
}

void free_sized(void *ptr, size_t size)
{
    (void)size;
    free(ptr);
}

void free_aligned_sized(void *ptr, size_t alignment, size_t size)
{
    (void)alignment;
    (void)size;
    free(ptr);
}

void *realloc(void *ptr, size_t size)
{
    if (!ptr)
        return malloc(size);
    if (size == 0) {
        free(ptr);
        return NULL;
    }
    pthread_mutex_lock(&mem_lock);
    hdr_t *h = (hdr_t *)((unsigned char *)ptr - 16);
    size_t old = h->size;
    if (old >= size) {
        /* shrinking in place is allowed; keep the block (no copy) */
        h->size = size;
        pthread_mutex_unlock(&mem_lock);
        return ptr;
    }
    void *q = malloc_u(size);
    if (q) {
        unsigned char *src = ptr, *dst = q;
        for (size_t i = 0; i < old; i++)
            dst[i] = src[i];
        free_u(ptr);
    }
    pthread_mutex_unlock(&mem_lock);
    return q;
}

size_t memalignment(const void *ptr)
{
    uintptr_t a = (uintptr_t)ptr;
    return a & (0 - a);   /* largest power of two dividing the address */
}
