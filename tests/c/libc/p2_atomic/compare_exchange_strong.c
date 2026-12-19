#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_compare_exchange_strong libc.stdatomic.atomic_compare_exchange_strong_explicit libc.stdatomic.atomic_intptr_t
// atomic_compare_exchange_strong: success and failure paths.  On failure the
// value at *expected is updated with the observed value and the object is left
// untouched; on success *expected is unchanged.
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    atomic_int a;
    atomic_init(&a, 10);

    int expected = 10;
    if (!atomic_compare_exchange_strong(&a, &expected, 20)) return 1;   /* success */
    if (expected != 10) return 2;                                       /* unchanged on success */
    if (atomic_load(&a) != 20) return 3;

    expected = 999;
    if (atomic_compare_exchange_strong(&a, &expected, 30)) return 4;    /* must fail */
    if (expected != 20) return 5;                                       /* updated with actual */
    if (atomic_load(&a) != 20) return 6;

    /* explicit success/failure orders */
    if (!atomic_compare_exchange_strong_explicit(&a, &expected, 40,
                                                 memory_order_acq_rel,
                                                 memory_order_acquire)) return 7;
    if (atomic_load(&a) != 40) return 8;

    expected = 1;
    if (atomic_compare_exchange_strong_explicit(&a, &expected, 30,
                                                memory_order_release,
                                                memory_order_relaxed)) return 9;
    if (expected != 40) return 10;
    if (atomic_load(&a) != 40) return 11;

    /* CAS on a pointer object */
    int x = 1, y = 2;
    atomic_intptr_t p;
    atomic_init(&p, (intptr_t)&x);
    intptr_t pe = (intptr_t)&x;
    if (!atomic_compare_exchange_strong(&p, &pe, (intptr_t)&y)) return 12;
    if ((int *)atomic_load(&p) != &y) return 13;

    puts("OK p2a03_compare_exchange_strong");
    return 0;
}
