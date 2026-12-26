#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_compare_exchange_weak libc.stdatomic.atomic_compare_exchange_weak_explicit libc.stdatomic.atomic_long
// atomic_compare_exchange_weak may fail spuriously, so it is used in the
// canonical retry loop; the final value is exact either way.
#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    atomic_int a;
    atomic_init(&a, 0);

    /* weak CAS loop: bring the object from 0 to 10 in one step */
    int expected;
    do {
        expected = atomic_load(&a);
    } while (!atomic_compare_exchange_weak(&a, &expected, expected + 10));
    if (atomic_load(&a) != 10) return 1;

    /* a weak CAS that must fail updates *expected with the observed value */
    expected = 12345;
    if (atomic_compare_exchange_weak(&a, &expected, 77)) return 2;
    if (expected != 10) return 3;

    /* weak CAS with explicit orders */
    expected = 10;
    if (!atomic_compare_exchange_weak_explicit(&a, &expected, 20,
                                               memory_order_acquire,
                                               memory_order_acquire)) return 4;
    if (atomic_load(&a) != 20) return 5;

    /* weak CAS on atomic_long */
    atomic_long l;
    atomic_init(&l, -5L);
    long le = -5L;
    if (!atomic_compare_exchange_weak(&l, &le, 99L)) return 6;
    if (le != -5L) return 7;
    if (atomic_load(&l) != 99L) return 8;

    /* a weak CAS loop that runs several iterations */
    long total = 0;
    atomic_init(&l, 0);
    for (int i = 0; i < 5; i++) {
        do {
            le = atomic_load(&l);
        } while (!atomic_compare_exchange_weak(&l, &le, le + 1));
        total++;
    }
    if (total != 5 || atomic_load(&l) != 5L) return 9;

    puts("OK p2a04_compare_exchange_weak");
    return 0;
}
