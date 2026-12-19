// FEATURES: libc.stdatomic.atomic_fetch_add libc.stdatomic.atomic_fetch_sub libc.stdatomic.atomic_fetch_and libc.stdatomic.atomic_fetch_or libc.stdatomic.atomic_fetch_xor
// Atomic fetch-op arithmetic and bit ops, single-threaded exactness.
// ORACLE: any
// TIMEOUT: 20
#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    atomic_int a;
    atomic_init(&a, 100);
    if (atomic_fetch_add(&a, 5) != 100) return 1;
    if (atomic_fetch_add(&a, -2) != 105) return 2;
    if (atomic_load(&a) != 103) return 3;

    if (atomic_fetch_sub(&a, 3) != 103) return 4;
    if (atomic_load(&a) != 100) return 5;

    atomic_fetch_and(&a, 0x7f);           /* 100 & 0x7f = 100 */
    if (atomic_load(&a) != 100) return 6;
    atomic_fetch_and(&a, 0x1c);           /* 0x64 & 0x1c = 0x04 */
    if (atomic_load(&a) != 0x04) return 7;
    atomic_fetch_or(&a, 0x3);             /* 0x04 | 3 = 0x07 */
    if (atomic_load(&a) != 0x07) return 8;
    if (atomic_fetch_xor(&a, 0xff) != 0x07) return 9;
    if (atomic_load(&a) != (int)(0x07 ^ 0xff)) return 10;

    /* unsigned wraparound is defined */
    atomic_uint u;
    atomic_init(&u, 0u);
    atomic_fetch_sub(&u, 1u);
    if (atomic_load(&u) != 0xffffffffu) return 11;

    /* long long */
    atomic_llong l;
    atomic_init(&l, 0LL);
    if (atomic_fetch_add(&l, (long long)1 << 40) != 0) return 12;
    if (atomic_load(&l) != (1LL << 40)) return 13;

    puts("OK atomic_fetch_ops");
    return 0;
}
