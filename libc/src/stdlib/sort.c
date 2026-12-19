/*
 * sort.c — C23 searching and sorting (7.22.5): qsort, bsearch.
 *
 * qsort is an introsort: non-recursive quicksort on an explicit stack with a
 * depth limit; ranges that exhaust the limit fall back to heapsort (worst
 * case O(n log n)), tiny ranges use insertion sort.  Elements are moved
 * byte-wise so any element size works without calling <string.h>.
 *
 * C23 only, no builtins beyond docs/DESIGN.md §3, no inline assembly.
 */
#include <stddef.h>

typedef int (*cmp_fn)(const void *, const void *);

static void swap_bytes(unsigned char *a, unsigned char *b, size_t w)
{
    while (w--) {
        unsigned char t = *a;
        *a++ = *b;
        *b++ = t;
    }
}

static void insertion_sort(unsigned char *base, size_t n, size_t w, cmp_fn cmp)
{
    for (size_t i = 1; i < n; i++)
        for (size_t j = i; j > 0 && cmp(base + (j - 1) * w, base + j * w) > 0; j--)
            swap_bytes(base + (j - 1) * w, base + j * w, w);
}

/* Sift base[root] down inside the heap base[0..n) (max-heap by cmp). */
static void sift_down(unsigned char *base, size_t root, size_t n, size_t w, cmp_fn cmp)
{
    for (;;) {
        size_t child = 2 * root + 1;
        if (child >= n)
            return;
        if (child + 1 < n && cmp(base + (child + 1) * w, base + child * w) > 0)
            child++;
        if (cmp(base + child * w, base + root * w) <= 0)
            return;
        swap_bytes(base + child * w, base + root * w, w);
        root = child;
    }
}

static void heap_sort(unsigned char *base, size_t n, size_t w, cmp_fn cmp)
{
    if (n < 2)
        return;
    for (size_t i = n / 2; i-- > 0;)
        sift_down(base, i, n, w, cmp);
    for (size_t end = n; end > 1; end--) {
        swap_bytes(base, base + (end - 1) * w, w);
        sift_down(base, 0, end - 1, w, cmp);
    }
}

/* Stack frame: half-open element range [lo, hi) plus remaining depth. */
struct frame {
    size_t lo, hi;
    int depth;
};

void qsort(void *base_v, size_t nmemb, size_t size,
           int (*compar)(const void *, const void *))
{
    unsigned char *base = base_v;
    if (!base || nmemb < 2 || size == 0)
        return;

    /* depth limit ~ 2*log2(nmemb): beyond it the partitioning is degenerate */
    int limit = 0;
    for (size_t t = nmemb; t; t >>= 1)
        limit++;
    limit *= 2;

    struct frame stack[96];
    int sp = 0;
    stack[sp].lo = 0;
    stack[sp].hi = nmemb;
    stack[sp].depth = limit;
    sp++;

    while (sp > 0) {
        sp--;
        size_t lo = stack[sp].lo, hi = stack[sp].hi;
        int d = stack[sp].depth;
        size_t n = hi - lo;
        if (n <= 16) {
            insertion_sort(base + lo * size, n, size, compar);
            continue;
        }
        if (d <= 0) {
            heap_sort(base + lo * size, n, size, compar);
            continue;
        }
        /* median-of-three pivot: order lo, mid, hi-1, pivot at hi-1 */
        size_t mid = lo + n / 2, last = hi - 1;
        if (compar(base + mid * size, base + lo * size) < 0)
            swap_bytes(base + mid * size, base + lo * size, size);
        if (compar(base + last * size, base + lo * size) < 0)
            swap_bytes(base + last * size, base + lo * size, size);
        if (compar(base + last * size, base + mid * size) < 0)
            swap_bytes(base + last * size, base + mid * size, size);
        swap_bytes(base + mid * size, base + last * size, size);
        /* Lomuto partition around base[last] (the pivot) */
        size_t i = lo;
        for (size_t j = lo; j < last; j++)
            if (compar(base + j * size, base + last * size) < 0) {
                swap_bytes(base + i * size, base + j * size, size);
                i++;
            }
        swap_bytes(base + i * size, base + last * size, size);
        /* recurse into the smaller half, push the larger: stack <= log2(n) */
        size_t lsize = i - lo, rsize = hi - (i + 1);
        if (lsize > rsize) {
            stack[sp].lo = lo;
            stack[sp].hi = i;
            stack[sp].depth = d - 1;
            sp++;
            lo = i + 1;
        } else {
            stack[sp].lo = i + 1;
            stack[sp].hi = hi;
            stack[sp].depth = d - 1;
            sp++;
            hi = i;
        }
        /* continue with the other half in-place */
        stack[sp].lo = lo;
        stack[sp].hi = hi;
        stack[sp].depth = d - 1;
        sp++;
    }
}

void *bsearch(const void *key, const void *base_v, size_t nmemb, size_t size,
              int (*compar)(const void *, const void *))
{
    const unsigned char *base = base_v;
    size_t n = nmemb;
    while (n > 0) {
        size_t mid = n / 2;
        const unsigned char *p = base + mid * size;
        int c = compar(key, p);
        if (c == 0)
            return (void *)p;
        if (c < 0) {
            n = mid;
        } else {
            base = p + size;
            n -= mid + 1;
        }
    }
    return NULL;
}
