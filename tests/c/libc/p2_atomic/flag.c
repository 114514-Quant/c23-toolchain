#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_flag libc.stdatomic.ATOMIC_FLAG_INIT libc.stdatomic.atomic_flag_test_and_set libc.stdatomic.atomic_flag_test_and_set_explicit libc.stdatomic.atomic_flag_clear libc.stdatomic.atomic_flag_clear_explicit
// atomic_flag: ATOMIC_FLAG_INIT, test_and_set/clear and their explicit
// variants.  test_and_set returns the *previous* state.
// ORACLE: any
#include <stdatomic.h>
#include <stdio.h>

static atomic_flag fl = ATOMIC_FLAG_INIT;

int main(void)
{
    if (atomic_flag_test_and_set(&fl)) return 1;       /* was clear */
    if (!atomic_flag_test_and_set(&fl)) return 2;      /* was set */
    atomic_flag_clear(&fl);

    if (atomic_flag_test_and_set_explicit(&fl, memory_order_acquire)) return 3;
    atomic_flag_clear_explicit(&fl, memory_order_release);
    if (atomic_flag_test_and_set_explicit(&fl, memory_order_seq_cst)) return 4;
    atomic_flag_clear_explicit(&fl, memory_order_seq_cst);
    if (atomic_flag_test_and_set_explicit(&fl, memory_order_relaxed)) return 5;
    atomic_flag_clear_explicit(&fl, memory_order_relaxed);

    /* the flag is clear again after the last clear */
    if (atomic_flag_test_and_set(&fl)) return 6;
    atomic_flag_clear(&fl);
    if (atomic_flag_test_and_set(&fl)) return 7;

    puts("OK p2a10_flag");
    return 0;
}
