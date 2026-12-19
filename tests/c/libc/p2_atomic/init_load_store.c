#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_init libc.stdatomic.atomic_store libc.stdatomic.atomic_load libc.stdatomic.atomic_int libc.stdatomic.atomic_long libc.stdatomic.atomic_bool
// atomic_init, atomic_store and atomic_load round trips on several widths;
// static atomic objects are zero-initialized; automatic atomic objects are
// initialized with a plain initializer (the C11 spelling ATOMIC_VAR_INIT has
// its own -std=c17 test, atomic_var_init.c).
// ORACLE: any
// TIMEOUT: 20
#include <stdatomic.h>
#include <stdio.h>

static atomic_int si;                     /* static: zero-initialized */
static atomic_long sl;
static atomic_uchar uc;

int main(void)
{
    atomic_int a;
    atomic_init(&a, 5);
    if (atomic_load(&a) != 5) return 1;
    atomic_store(&a, -7);
    if (atomic_load(&a) != -7) return 2;

    atomic_long l;
    atomic_init(&l, 1234567890123L);
    if (atomic_load(&l) != 1234567890123L) return 3;
    atomic_store(&l, -1L);
    if (atomic_load(&l) != -1L) return 4;

    atomic_size_t n;
    atomic_init(&n, (size_t)0);
    if (atomic_load(&n) != (size_t)0) return 5;
    atomic_store(&n, (size_t)-1);
    if (atomic_load(&n) != (size_t)-1) return 6;

    atomic_uchar c;
    atomic_init(&c, 250);
    atomic_store(&c, 3);
    if (atomic_load(&c) != 3) return 7;

    atomic_bool b;
    atomic_init(&b, 1);
    if (!atomic_load(&b)) return 8;
    atomic_store(&b, 0);
    if (atomic_load(&b)) return 9;

    if (atomic_load(&si) != 0) return 10;
    if (atomic_load(&sl) != 0) return 11;
    if (atomic_load(&uc) != 0) return 12;

    atomic_store(&si, 42);
    if (atomic_load(&si) != 42) return 13;

    /* a plain initializer initializes an automatic atomic object; the C11
     * spelling ATOMIC_VAR_INIT has its own -std=c17 test (atomic_var_init) */
    atomic_int v = 99;
    if (atomic_load(&v) != 99) return 14;

    puts("OK p2a01_init_load_store");
    return 0;
}
