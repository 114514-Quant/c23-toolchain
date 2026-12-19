// FEATURES: libc.ctype.toupper libc.ctype.islower
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.2.2: in the "C" locale toupper maps exactly a-z (0x61-0x7A) to the
 * corresponding A-Z and leaves every other value in 0..255 and EOF unchanged. */
int main(void) {
  int c;
  for (c = 'a'; c <= 'z'; c++)
    if (toupper(c) != c - 0x20) return 1;
  for (c = 0; c < 256; c++)
    if ((c < 'a' || c > 'z') && toupper(c) != c) return 2;
  if (toupper(EOF) != EOF) return 3;
  return 0;
}
