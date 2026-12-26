// FEATURES: libc.stdatomic.atomic_store libc.stdatomic.atomic_load libc.stdatomic.atomic_exchange libc.stdatomic.atomic_compare_exchange_strong libc.stdatomic.atomic_init
// Basic atomic operations on several widths: store/load round trips,
// exchange, and compare_exchange_strong success and failure (expected is
// left untouched on failure).
// ORACLE: any
// TIMEOUT: 20
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    atomic_int a;
    atomic_init(&a, 5);
    if (atomic_load(&a) != 5) return 1;

    atomic_store(&a, 7);
    if (atomic_load(&a) != 7) return 2;
    if (atomic_exchange(&a, 9) != 7) return 3;
    if (atomic_load(&a) != 9) return 4;

    int expected = 9;
    if (!atomic_compare_exchange_strong(&a, &expected, 11)) return 5;
    if (atomic_load(&a) != 11) return 6;

    expected = 999;                       /* wrong: CAS must fail */
    if (atomic_compare_exchange_strong(&a, &expected, 13)) return 7;
    if (expected != 11) return 8;         /* expected updated with actual */
    if (atomic_load(&a) != 11) return 9;

    /* pointer atomics */
    int x = 1, y = 2;
    atomic_intptr_t p;
    atomic_init(&p, (intptr_t)&x);
    int *q = (int *)atomic_exchange(&p, (intptr_t)&y);
    if (q != &x) return 10;
    if ((int *)atomic_load(&p) != &y) return 11;

    /* size_t and long long widths */
    atomic_size_t n;
    atomic_init(&n, (size_t)0);
    if (atomic_fetch_add(&n, (size_t)5) != 0) return 12;
    if (atomic_load(&n) != 5) return 13;

    atomic_llong l;
    atomic_init(&l, -3LL);
    if (atomic_load(&l) != -3LL) return 14;

    /* explicit order variants compile and behave */
    atomic_store_explicit(&a, 21, memory_order_relaxed);
    if (atomic_load_explicit(&a, memory_order_seq_cst) != 21) return 15;
    if (atomic_exchange_explicit(&a, 22, memory_order_acq_rel) != 21) return 16;

    puts("OK atomic_basic");
    return 0;
}
