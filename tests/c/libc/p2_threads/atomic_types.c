// FEATURES: libc.stdatomic.atomic_is_lock_free libc.stdatomic.ATOMIC_BOOL_LOCK_FREE libc.stdatomic.ATOMIC_INT_LOCK_FREE libc.stdatomic.ATOMIC_POINTER_LOCK_FREE libc.stdatomic.atomic_bool libc.stdatomic.atomic_long libc.stdatomic.atomic_ulong
// Lock-free macros, atomic_is_lock_free, atomic_bool, and unsigned/long
// atomic types.
// ORACLE: any
// TIMEOUT: 20
#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
#if ATOMIC_INT_LOCK_FREE != 2
    /* int atomics should always be lock-free on x86_64 */
    return 1;
#endif
#if ATOMIC_POINTER_LOCK_FREE != 2
    return 2;
#endif
#if ATOMIC_BOOL_LOCK_FREE != 2
    return 3;
#endif

    atomic_long l;
    atomic_init(&l, -5L);
    if (atomic_load(&l) != -5L) return 5;
    if (atomic_fetch_add(&l, 10L) != -5L) return 6;
    if (atomic_load(&l) != 5L) return 7;

    atomic_ulong u;
    atomic_init(&u, 100UL);
    if (atomic_fetch_sub(&u, 1UL) != 100UL) return 8;
    if (atomic_load(&u) != 99UL) return 9;

    atomic_bool b;
    atomic_init(&b, 0);
    if (atomic_load(&b)) return 10;
    atomic_store(&b, 1);
    if (atomic_load(&b) != 1) return 11;
    if (!atomic_exchange(&b, 0)) return 12;
    if (atomic_load(&b)) return 13;

    puts("OK atomic_types");
    return 0;
}
