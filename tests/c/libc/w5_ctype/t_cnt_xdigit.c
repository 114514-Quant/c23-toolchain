// FEATURES: libc.ctype.isxdigit
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.12: isxdigit is true for the 10 decimal digits and the 6+6
 * hexadecimal letters A-F / a-f: 22 characters. */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (isxdigit(c)) n++;
  if (n != 22) return 1;
  if (isxdigit(EOF)) return 2;
  if (!isxdigit('0') || !isxdigit('9') || !isxdigit('a') || !isxdigit('f') ||
      !isxdigit('A') || !isxdigit('F'))
    return 3;
  if (isxdigit('g') || isxdigit('G') || isxdigit('`') || isxdigit('@') ||
      isxdigit('/') || isxdigit(':') || isxdigit(' ') || isxdigit(0x7F) ||
      isxdigit(0x80) || isxdigit(0xFF))
    return 4;
  return 0;
}
