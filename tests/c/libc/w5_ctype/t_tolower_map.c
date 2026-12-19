// FEATURES: libc.ctype.tolower libc.ctype.isupper
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.2.1: in the "C" locale tolower maps exactly A-Z (0x41-0x5A) to the
 * corresponding a-z and leaves every other value in 0..255 and EOF unchanged. */
int main(void) {
  int c;
  for (c = 'A'; c <= 'Z'; c++)
    if (tolower(c) != c + 0x20) return 1;
  for (c = 0; c < 256; c++)
    if ((c < 'A' || c > 'Z') && tolower(c) != c) return 2;
  if (tolower(EOF) != EOF) return 3;
  return 0;
}
