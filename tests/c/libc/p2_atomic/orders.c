#define _GNU_SOURCE
// FEATURES: libc.stdatomic.memory_order libc.stdatomic.memory_order_seq_cst libc.stdatomic.memory_order_relaxed libc.stdatomic.atomic_store_explicit libc.stdatomic.atomic_load_explicit libc.stdatomic.atomic_fetch_add_explicit libc.stdatomic.atomic_exchange_explicit
// Every memory_order constant is accepted by every *_explicit function; in a
// single thread the results are exact for all of them.
// ORACLE: any
#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    const memory_order orders[6] = {
        memory_order_relaxed, memory_order_consume, memory_order_acquire,
        memory_order_release, memory_order_acq_rel, memory_order_seq_cst
    };

    /* the six constants are distinct */
    for (int i = 0; i < 6; i++)
        for (int k = i + 1; k < 6; k++)
            if (orders[i] == orders[k]) return 1;

    atomic_int a;
    atomic_init(&a, 0);
    for (int i = 0; i < 6; i++) {
        atomic_store_explicit(&a, i + 10, orders[i]);
        if (atomic_load_explicit(&a, orders[i]) != i + 10) return 2;
        if (atomic_exchange_explicit(&a, i + 20, orders[i]) != i + 10) return 3;
        if (atomic_load_explicit(&a, orders[i]) != i + 20) return 4;
        if (atomic_fetch_add_explicit(&a, 1, orders[i]) != i + 20) return 5;
        if (atomic_load_explicit(&a, orders[i]) != i + 21) return 6;
    }

    /* compare_exchange with explicit success/failure orders */
    int expected = 26;
    if (!atomic_compare_exchange_strong_explicit(&a, &expected, 30,
                                                 memory_order_seq_cst,
                                                 memory_order_seq_cst)) return 7;
    for (int i = 0; i < 6; i++) {
        int cur = atomic_load(&a);
        memory_order fail = orders[i] == memory_order_release
                                || orders[i] == memory_order_acq_rel
                                ? memory_order_acquire
                                : orders[i];
        if (!atomic_compare_exchange_weak_explicit(&a, &cur, cur + 1,
                                                   orders[i], fail)) return 8;
        if (atomic_load(&a) != cur + 1) return 9;
    }

    /* atomic_flag-style ops are not part of memory_order coverage here, but
     * the default (non-explicit) forms must behave like seq_cst */
    atomic_store(&a, 7);
    if (atomic_load(&a) != 7) return 10;
    if (atomic_exchange(&a, 8) != 7) return 11;

    puts("OK p2a12_orders");
    return 0;
}
