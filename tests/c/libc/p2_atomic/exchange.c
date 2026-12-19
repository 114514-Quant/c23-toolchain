#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_exchange libc.stdatomic.atomic_exchange_explicit libc.stdatomic.atomic_bool libc.stdatomic.atomic_intptr_t
// atomic_exchange swaps and returns the previous value; the explicit variants
// accept every memory order; works on integers, bools and pointers.
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    atomic_int a;
    atomic_init(&a, 1);
    if (atomic_exchange(&a, 5) != 1) return 1;
    if (atomic_load(&a) != 5) return 2;
    if (atomic_exchange(&a, 9) != 5) return 3;

    if (atomic_exchange_explicit(&a, 11, memory_order_relaxed) != 9) return 4;
    if (atomic_exchange_explicit(&a, 13, memory_order_acquire) != 11) return 5;
    if (atomic_exchange_explicit(&a, 15, memory_order_release) != 13) return 6;
    if (atomic_exchange_explicit(&a, 17, memory_order_acq_rel) != 15) return 7;
    if (atomic_exchange_explicit(&a, 19, memory_order_seq_cst) != 17) return 8;
    if (atomic_load(&a) != 19) return 9;

    /* pointer exchange */
    int x = 1, y = 2;
    atomic_intptr_t p;
    atomic_init(&p, (intptr_t)&x);
    if ((int *)atomic_exchange(&p, (intptr_t)&y) != &x) return 10;
    if ((int *)atomic_load(&p) != &y) return 11;

    /* atomic_bool exchange */
    atomic_bool b;
    atomic_init(&b, 0);
    if (atomic_exchange(&b, 1) != 0) return 12;
    if (atomic_exchange(&b, 0) != 1) return 13;
    if (atomic_load(&b)) return 14;

    puts("OK p2a02_exchange");
    return 0;
}
