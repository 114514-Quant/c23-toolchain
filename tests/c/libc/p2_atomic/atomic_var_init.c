#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_int libc.stdatomic.atomic_long libc.stdatomic.atomic_load
// ATOMIC_VAR_INIT spells the initializer of an automatic atomic object in
// the C11 form.  C23 removed the macro, so this test compiles in C17 mode;
// this header still defines it there (see doc/libc-atomic.texi).
// ORACLE: any
// TIMEOUT: 20
// CFLAGS: -std=c17
#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    atomic_int a = ATOMIC_VAR_INIT(42);
    if (atomic_load(&a) != 42) return 1;
    atomic_int b = ATOMIC_VAR_INIT(-7);
    if (atomic_load(&b) != -7) return 2;
    atomic_long l = ATOMIC_VAR_INIT(1234567890123L);
    if (atomic_load(&l) != 1234567890123L) return 3;

    puts("OK p2a19_atomic_var_init");
    return 0;
}
