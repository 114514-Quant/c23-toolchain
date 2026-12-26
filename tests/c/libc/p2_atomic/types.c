#define _GNU_SOURCE
// FEATURES: libc.stdatomic.atomic_int libc.stdatomic.atomic_uint libc.stdatomic.atomic_long libc.stdatomic.atomic_ulong libc.stdatomic.atomic_llong libc.stdatomic.atomic_size_t libc.stdatomic.atomic_intptr_t libc.stdatomic.atomic_bool
// Round trips on every atomic integer typedef the header provides: each width
// (1/2/4/8 bytes, signed and unsigned) stores and loads its values exactly.
// RT(ty, val): init, load, store, load, exchange must all preserve val.
#include <stdatomic.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

#define RT(ty, val) do {                                                   \
        ty x;                                                              \
        atomic_init(&x, (val));                                            \
        if (atomic_load(&x) != (val)) return __LINE__;                     \
        atomic_store(&x, (val));                                           \
        if (atomic_load(&x) != (val)) return __LINE__;                     \
        if (atomic_exchange(&x, (val)) != (val)) return __LINE__;          \
    } while (0)

int main(void)
{
    RT(atomic_char, 'A');
    RT(atomic_schar, (signed char)-3);
    RT(atomic_uchar, (unsigned char)250);
    RT(atomic_short, (short)-300);
    RT(atomic_ushort, (unsigned short)65000);
    RT(atomic_int, -100000);
    RT(atomic_uint, 3000000000u);
    RT(atomic_long, -1234567890L);
    RT(atomic_ulong, 9876543210UL);
    RT(atomic_llong, -12345678901234LL);
    RT(atomic_ullong, 12345678901234ULL);
    RT(atomic_wchar_t, (wchar_t)100000);
    RT(atomic_int_least8_t, (int_least8_t)-100);
    RT(atomic_int_least16_t, (int_least16_t)-30000);
    RT(atomic_int_least32_t, (int_least32_t)-1000000000);
    RT(atomic_int_least64_t, (int_least64_t)-5000000000LL);
    RT(atomic_uint_least8_t, (uint_least8_t)200);
    RT(atomic_uint_least16_t, (uint_least16_t)60000);
    RT(atomic_uint_least32_t, (uint_least32_t)4000000000u);
    RT(atomic_uint_least64_t, (uint_least64_t)10000000000ULL);
    RT(atomic_int_fast8_t, (int_fast8_t)-100);
    RT(atomic_int_fast16_t, (int_fast16_t)-30000);
    RT(atomic_int_fast32_t, (int_fast32_t)-1000000000);
    RT(atomic_int_fast64_t, (int_fast64_t)-5000000000LL);
    RT(atomic_uint_fast8_t, (uint_fast8_t)200);
    RT(atomic_uint_fast16_t, (uint_fast16_t)60000);
    RT(atomic_uint_fast32_t, (uint_fast32_t)4000000000u);
    RT(atomic_uint_fast64_t, (uint_fast64_t)10000000000ULL);
    RT(atomic_size_t, (size_t)123456);
    RT(atomic_ptrdiff_t, (ptrdiff_t)-123456);
    RT(atomic_intptr_t, (intptr_t)-123456);
    RT(atomic_uintptr_t, (uintptr_t)123456);
    RT(atomic_intmax_t, (intmax_t)-12345678901234LL);
    RT(atomic_uintmax_t, (uintmax_t)12345678901234ULL);
    RT(atomic_bool, 1);

    puts("OK p2a08_types");
    return 0;
}
