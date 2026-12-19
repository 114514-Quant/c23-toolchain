#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_fetch_and libc.stdatomic.atomic_fetch_and_explicit libc.stdatomic.atomic_fetch_or libc.stdatomic.atomic_fetch_or_explicit libc.stdatomic.atomic_fetch_xor libc.stdatomic.atomic_fetch_xor_explicit libc.stdatomic.atomic_ulong
// atomic_fetch_and / _or / _xor return the previous value; bit patterns exact.
// ORACLE: any
// TIMEOUT: 20
#include <stdatomic.h>
#include <stdio.h>

int main(void)
{
    atomic_uint u;
    atomic_init(&u, 0xF0u);
    if (atomic_fetch_or(&u, 0x0Fu) != 0xF0u) return 1;
    if (atomic_load(&u) != 0xFFu) return 2;
    if (atomic_fetch_and(&u, 0x3Cu) != 0xFFu) return 3;
    if (atomic_load(&u) != 0x3Cu) return 4;
    if (atomic_fetch_xor(&u, 0xFFu) != 0x3Cu) return 5;
    if (atomic_load(&u) != 0xC3u) return 6;

    /* explicit variants */
    if (atomic_fetch_or_explicit(&u, 0x40u, memory_order_seq_cst) != 0xC3u) return 7;
    if (atomic_load(&u) != 0xC3u) return 8;          /* 0x40 already set */
    if (atomic_fetch_and_explicit(&u, 0x7Fu, memory_order_acquire) != 0xC3u) return 9;
    if (atomic_load(&u) != 0x43u) return 10;
    if (atomic_fetch_xor_explicit(&u, 0x00u, memory_order_relaxed) != 0x43u) return 11;
    if (atomic_load(&u) != 0x43u) return 12;

    atomic_ulong ul;
    atomic_init(&ul, 0x100ul);
    if (atomic_fetch_or(&ul, 0x1ul) != 0x100ul) return 13;
    if (atomic_load(&ul) != 0x101ul) return 14;
    if (atomic_fetch_and(&ul, 0xFFul) != 0x101ul) return 15;
    if (atomic_load(&ul) != 0x01ul) return 16;

    puts("OK p2a06_fetch_logic");
    return 0;
}
