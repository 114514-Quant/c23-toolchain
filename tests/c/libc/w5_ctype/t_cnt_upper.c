// FEATURES: libc.ctype.isupper
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.11: isupper in the "C" locale is true only for the 26 uppercase
 * letters A-Z. */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (isupper(c)) n++;
  if (n != 26) return 1;
  if (isupper(EOF)) return 2;
  if (!isupper('A') || !isupper('M') || !isupper('Z')) return 3;
  if (isupper('a') || isupper('z') || isupper('@') || isupper('[') ||
      isupper('`') || isupper('0') || isupper(' ') || isupper(0x7F) ||
      isupper(0x80) || isupper(0xFF))
    return 4;
  return 0;
}
