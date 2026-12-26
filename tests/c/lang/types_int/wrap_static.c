// FEATURES: lang.type.unsigned-wrap
// MODE: compile
#include <limits.h>
/* unsigned arithmetic is modular (2^N) */
_Static_assert(0u - 1u == 4294967295u, "");
_Static_assert(4294967295u + 1u == 0u, "");
_Static_assert(65536u * 65536u == 0u, "");
_Static_assert(3u * 1431655766u == 2u, "");
_Static_assert(0uL - 1 == ULONG_MAX, "");
_Static_assert(ULONG_MAX + 1 == 0, "");
_Static_assert(0ull - 1 == 18446744073709551615ull, "");
_Static_assert(18446744073709551615ull + 1 == 0, "");
_Static_assert((unsigned char)255 + 1 == 256, "promotes before wrap");
_Static_assert((unsigned short)65535 + 1 == 65536, "promotes before wrap 2");

int main(void) { return 0; }
