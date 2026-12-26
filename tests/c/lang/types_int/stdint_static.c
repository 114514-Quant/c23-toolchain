// FEATURES: lang.type.int-sizes
// MODE: compile
#include <stddef.h>
#include <stdint.h>
_Static_assert(sizeof(int8_t) == 1, "");
_Static_assert(sizeof(int16_t) == 2, "");
_Static_assert(sizeof(int32_t) == 4, "");
_Static_assert(sizeof(int64_t) == 8, "");
_Static_assert(sizeof(uint8_t) == 1, "");
_Static_assert(sizeof(uint16_t) == 2, "");
_Static_assert(sizeof(uint32_t) == 4, "");
_Static_assert(sizeof(uint64_t) == 8, "");
_Static_assert(sizeof(intptr_t) == 8, "");
_Static_assert(sizeof(uintptr_t) == 8, "");
_Static_assert(sizeof(intmax_t) == 8, "");
_Static_assert(sizeof(uintmax_t) == 8, "");
_Static_assert(sizeof(size_t) == 8, "");
_Static_assert(sizeof(ptrdiff_t) == 8, "");
_Static_assert(INT8_MAX == 127, "");
_Static_assert(INT16_MAX == 32767, "");
_Static_assert(INT32_MAX == 2147483647, "");
_Static_assert(INT64_MAX == 9223372036854775807L, "");
_Static_assert(UINT8_MAX == 255, "");
_Static_assert(UINT16_MAX == 65535, "");
_Static_assert(UINT32_MAX == 4294967295U, "");
_Static_assert(UINT64_MAX == 18446744073709551615ULL, "");
_Static_assert(SIZE_MAX == UINT64_MAX, "");
_Static_assert(INTMAX_MAX == INT64_MAX, "");
_Static_assert(INTPTR_MAX == INT64_MAX, "");

int main(void) { return 0; }
