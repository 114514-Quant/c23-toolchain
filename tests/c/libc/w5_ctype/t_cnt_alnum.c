// FEATURES: libc.ctype.isalnum
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.1: isalnum in the "C" locale is true for the 10 digits and the
 * 26 basic uppercase + 26 basic lowercase letters: 62 characters total. */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (isalnum(c)) n++;
  if (n != 62) return 1;
  if (isalnum(EOF)) return 2;
  if (!isalnum('0') || !isalnum('9') || !isalnum('a') || !isalnum('z') ||
      !isalnum('A') || !isalnum('Z'))
    return 3;
  if (isalnum(' ') || isalnum('/') || isalnum(':') || isalnum('@') ||
      isalnum('[') || isalnum('`') || isalnum('{') || isalnum('~') ||
      isalnum(0) || isalnum(0x1F) || isalnum(0x20) || isalnum(0x7F) ||
      isalnum(0x80) || isalnum(0xFF))
    return 4;
  return 0;
}
