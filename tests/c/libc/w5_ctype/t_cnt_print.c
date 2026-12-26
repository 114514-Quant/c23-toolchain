// FEATURES: libc.ctype.isprint
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.8: isprint in the "C" locale is true for the 95 printing
 * characters 0x20-0x7E (space included). */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (isprint(c)) n++;
  if (n != 95) return 1;
  if (isprint(EOF)) return 2;
  if (!isprint(' ') || !isprint('!') || !isprint('0') || !isprint('A') ||
      !isprint('a') || !isprint('~'))
    return 3;
  if (isprint(0) || isprint(0x1F) || isprint(0x7F) || isprint(0x80) ||
      isprint(0xFF))
    return 4;
  return 0;
}
