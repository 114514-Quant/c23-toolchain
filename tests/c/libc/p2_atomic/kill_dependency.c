#define _GNU_SOURCE
// FEATURES: libc.stdatomic.kill_dependency libc.stdatomic.atomic_load_explicit libc.stdatomic.memory_order_relaxed libc.stdatomic.memory_order_seq_cst
// kill_dependency breaks a dependency chain; combined with relaxed loads the
// values stay exact in a single thread.  memory_order_consume is accepted too.
// ORACLE: any
#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    atomic_int a;
    atomic_init(&a, 42);

    int v = atomic_load_explicit(&a, memory_order_relaxed);
    int w = kill_dependency(v);
    if (w != 42) return 1;

    int x = kill_dependency(atomic_load_explicit(&a, memory_order_relaxed)) + 1;
    if (x != 43) return 2;

    /* kill_dependency is usable in ordinary integer expressions */
    if (kill_dependency(5) != 5) return 3;
    if (kill_dependency(2) + kill_dependency(3) != 5) return 4;

    /* consume loads are accepted and behave like any other load here */
    if (atomic_load_explicit(&a, memory_order_consume) != 42) return 5;
    if (atomic_load_explicit(&a, memory_order_seq_cst) != 42) return 6;

    puts("OK p2a11_kill_dependency");
    return 0;
}
