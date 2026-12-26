// p2/strdedup/embedded_nul: literals with embedded NUL bytes keep their full
// contiguous byte image.  They are NOT placed in mergeable SHF_STRINGS sections
// (the linker merges per NUL-terminated unit, which would tear the layout);
// reading past the first NUL with memcmp must see the remaining bytes.
// FEATURES: lang.expr.string-literal-obj lang.lex.string-lit
#include <stdio.h>
#include <string.h>
int main(void) {
  // two literals sharing the prefix a\0b\n but differing afterwards
  static const char lit1[6] = "a\0b\nc";   /* 61 00 62 0A 63 00 */
  static const char lit2[6] = "a\0b\n\0";   /* 61 00 62 0A 00 00 */
  char expect[5] = { 'a', 0, 'b', '\n', 0 };
  if (memcmp(lit2, expect, 5) != 0) return 1;   // needs 5 contiguous bytes
  if (memcmp(lit1, "a\0b\nc", 6) != 0) return 2;
  if (lit1[4] != 'c' || lit2[4] != 0) return 3;
  // interior pointer past the embedded NUL
  if (memcmp(lit2 + 2, "b\n\0", 3) != 0) return 4;
  // a lone NUL literal and its address stability
  const char *n1 = "\0x";
  const char *n2 = "\0x";
  if (n1 != n2) return 5;
  if (n1[0] != 0 || n1[1] != 'x' || n1[2] != 0) return 6;
  return 0;
}
