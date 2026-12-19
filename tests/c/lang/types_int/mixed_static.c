// FEATURES: lang.type.int-conv lang.type.uac
// MODE: compile
#include <limits.h>
#include <stdint.h>
_Static_assert(INT_MAX + 1u == 2147483648u, "int converts to unsigned");
_Static_assert(-1 == 0xFFFFFFFFu, "signed -1 becomes UINT_MAX");
_Static_assert((unsigned)-1 > INT_MAX, "");
_Static_assert(UINT_MAX + 1u == 0, "");
_Static_assert((unsigned long)SIZE_MAX == ULONG_MAX, "");

int main(void) { return 0; }
