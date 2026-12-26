#define _GNU_SOURCE
// FEATURES: libc.stdatomic.ATOMIC_BOOL_LOCK_FREE libc.stdatomic.ATOMIC_INT_LOCK_FREE libc.stdatomic.ATOMIC_POINTER_LOCK_FREE libc.stdatomic.atomic_is_lock_free
// The lock-free property macros are 2 (always lock-free) for every width the
// header provides, and atomic_is_lock_free agrees for each object type.
// ORACLE: any
// TIMEOUT: 20
#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    if (ATOMIC_BOOL_LOCK_FREE != 2) return 1;
    if (ATOMIC_CHAR_LOCK_FREE != 2) return 2;
    if (ATOMIC_CHAR16_T_LOCK_FREE != 2) return 3;
    if (ATOMIC_CHAR32_T_LOCK_FREE != 2) return 4;
    if (ATOMIC_WCHAR_T_LOCK_FREE != 2) return 5;
    if (ATOMIC_SHORT_LOCK_FREE != 2) return 6;
    if (ATOMIC_INT_LOCK_FREE != 2) return 7;
    if (ATOMIC_LONG_LOCK_FREE != 2) return 8;
    if (ATOMIC_LLONG_LOCK_FREE != 2) return 9;
    if (ATOMIC_POINTER_LOCK_FREE != 2) return 10;

    atomic_char c;
    atomic_short s;
    atomic_int i;
    atomic_long l;
    atomic_llong ll;
    atomic_bool b;
    atomic_flag f;
    int * _Atomic p;

    if (!atomic_is_lock_free(&c)) return 11;
    if (!atomic_is_lock_free(&s)) return 12;
    if (!atomic_is_lock_free(&i)) return 13;
    if (!atomic_is_lock_free(&p)) return 14;
    if (!atomic_is_lock_free(&l)) return 15;
    if (!atomic_is_lock_free(&ll)) return 16;
    if (!atomic_is_lock_free(&b)) return 17;
    if (!atomic_is_lock_free(&f)) return 18;

    puts("OK p2a09_lock_free");
    return 0;
}
