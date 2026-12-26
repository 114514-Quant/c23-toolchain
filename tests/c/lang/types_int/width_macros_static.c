// FEATURES: lang.type.int-sizes
// MODE: compile
#include <limits.h>
/* C23 width macros */
_Static_assert(CHAR_BIT == 8, "");
_Static_assert(SCHAR_WIDTH == 8, "");
_Static_assert(UCHAR_WIDTH == 8, "");
_Static_assert(CHAR_WIDTH == 8, "");
_Static_assert(SHRT_WIDTH == 16, "");
_Static_assert(USHRT_WIDTH == 16, "");
_Static_assert(INT_WIDTH == 32, "");
_Static_assert(UINT_WIDTH == 32, "");
_Static_assert(LONG_WIDTH == 64, "");
_Static_assert(ULONG_WIDTH == 64, "");
_Static_assert(LLONG_WIDTH == 64, "");
_Static_assert(ULLONG_WIDTH == 64, "");
_Static_assert(BOOL_WIDTH == 1, "");

int main(void) { return 0; }
