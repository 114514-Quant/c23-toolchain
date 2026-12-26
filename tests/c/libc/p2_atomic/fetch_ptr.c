#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_fetch_add libc.stdatomic.atomic_fetch_sub libc.stdatomic.atomic_intptr_t
// atomic_fetch_add / atomic_fetch_sub on atomic pointers step by the pointee
// size; the old pointer value is returned.  This element-scaled semantics
// matches clang; gcc's atomic_fetch_add treats a pointer operand as
// uintptr_t and adds the raw value without scaling, so the oracle for this
// test is clang only (see doc/libc-atomic.texi).
// ORACLE: clang
// TIMEOUT: 20
#include <stdatomic.h>
#include <stdint.h>
#include <stdio.h>

int main(void)
{
    static int arr[8] = {0, 10, 20, 30, 40, 50, 60, 70};
    int * _Atomic p;

    atomic_init(&p, arr);
    if (atomic_fetch_add(&p, 2) != arr) return 1;      /* old value: &arr[0] */
    if (atomic_load(&p) != arr + 2) return 2;
    if (*atomic_load(&p) != 20) return 3;
    if (atomic_fetch_sub(&p, 1) != arr + 2) return 4;
    if (atomic_load(&p) != arr + 1) return 5;
    if (*atomic_load(&p) != 10) return 6;

    /* the same arithmetic through atomic_intptr_t */
    atomic_intptr_t ip;
    atomic_init(&ip, (intptr_t)arr);
    if (atomic_fetch_add(&ip, (intptr_t)sizeof(int)) != (intptr_t)arr) return 7;
    if ((int *)atomic_load(&ip) != arr + 1) return 8;
    if (atomic_fetch_sub(&ip, (intptr_t)(3 * sizeof(int))) != (intptr_t)(arr + 1)) return 9;
    if ((int *)atomic_load(&ip) != arr - 2) return 10;

    puts("OK p2a07_fetch_ptr");
    return 0;
}
