// FEATURES: lang.type.char-signed
// MODE: compile
#include <limits.h>
/* plain char is signed on this target (docs/DESIGN.md section 2) */
_Static_assert(sizeof(char) == 1, "one byte");
_Static_assert((char)-1 == -1, "plain char is signed");
_Static_assert(CHAR_MIN < 0, "CHAR_MIN negative");
_Static_assert(CHAR_MIN == SCHAR_MIN, "CHAR_MIN == SCHAR_MIN");
_Static_assert(CHAR_MAX == SCHAR_MAX, "CHAR_MAX == SCHAR_MAX");
_Static_assert((char)200 == -56, "200 wraps to -56");
_Static_assert((char)0x80 == -128, "0x80 wraps");
_Static_assert((char)255 == -1, "255 wraps");
_Static_assert((char)0 == 0, "zero");
_Static_assert((char)127 == 127, "max");
_Static_assert((char)-128 == -128, "min");

int main(void) { return 0; }
