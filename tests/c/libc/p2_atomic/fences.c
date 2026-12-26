#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_thread_fence libc.stdatomic.atomic_signal_fence libc.stdatomic.memory_order_seq_cst
// atomic_thread_fence and atomic_signal_fence accept every memory order and
// are pure synchronization points: a single-threaded program must be unaffected.
// ORACLE: any
#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    atomic_int a;
    atomic_init(&a, 1);

    atomic_thread_fence(memory_order_relaxed);
    atomic_thread_fence(memory_order_consume);
    atomic_thread_fence(memory_order_acquire);
    atomic_thread_fence(memory_order_release);
    atomic_thread_fence(memory_order_acq_rel);
    atomic_thread_fence(memory_order_seq_cst);
    if (atomic_load(&a) != 1) return 1;

    atomic_signal_fence(memory_order_relaxed);
    atomic_signal_fence(memory_order_acquire);
    atomic_signal_fence(memory_order_release);
    atomic_signal_fence(memory_order_acq_rel);
    atomic_signal_fence(memory_order_seq_cst);
    if (atomic_load(&a) != 1) return 2;

    atomic_store(&a, 2);
    atomic_thread_fence(memory_order_seq_cst);
    if (atomic_load(&a) != 2) return 3;

    puts("OK p2a13_fences");
    return 0;
}
