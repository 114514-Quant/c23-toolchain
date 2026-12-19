#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_fetch_add libc.stdatomic.atomic_fetch_add_explicit libc.stdatomic.atomic_fetch_sub libc.stdatomic.atomic_fetch_sub_explicit libc.stdatomic.atomic_uint libc.stdatomic.atomic_llong
// atomic_fetch_add / atomic_fetch_sub return the value *before* the operation;
// negative deltas and unsigned wraparound are exact.
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdatomic.h>

int main(void)
{
    atomic_int a;
    atomic_init(&a, 100);
    if (atomic_fetch_add(&a, 5) != 100) return 1;
    if (atomic_fetch_add(&a, -2) != 105) return 2;
    if (atomic_load(&a) != 103) return 3;
    if (atomic_fetch_sub(&a, 3) != 103) return 4;
    if (atomic_fetch_sub(&a, -7) != 100) return 5;
    if (atomic_load(&a) != 107) return 6;

    if (atomic_fetch_add_explicit(&a, 1, memory_order_relaxed) != 107) return 7;
    if (atomic_fetch_sub_explicit(&a, 1, memory_order_seq_cst) != 108) return 8;
    if (atomic_fetch_add_explicit(&a, 0, memory_order_release) != 107) return 9;
    if (atomic_load(&a) != 107) return 10;

    /* unsigned wraparound is defined */
    atomic_uint u;
    atomic_init(&u, 0u);
    if (atomic_fetch_sub(&u, 1u) != 0u) return 11;
    if (atomic_load(&u) != UINT_MAX) return 12;
    if (atomic_fetch_add(&u, 1u) != UINT_MAX) return 13;
    if (atomic_load(&u) != 0u) return 14;

    atomic_llong l;
    atomic_init(&l, -3LL);
    if (atomic_fetch_add(&l, 10LL) != -3LL) return 15;
    if (atomic_load(&l) != 7LL) return 16;

    puts("OK p2a05_fetch_addsub");
    return 0;
}
