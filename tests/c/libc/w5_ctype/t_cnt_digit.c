// FEATURES: libc.ctype.isdigit
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.5: isdigit is true only for the 10 decimal digits '0'-'9'
 * (0x30-0x39). Unlike the other classification functions isdigit is not
 * locale-dependent. */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (isdigit(c)) n++;
  if (n != 10) return 1;
  if (isdigit(EOF)) return 2;
  for (c = '0'; c <= '9'; c++)
    if (!isdigit(c)) return 3;
  if (isdigit(':') || isdigit('/') || isdigit('a') || isdigit('A') ||
      isdigit(' ') || isdigit(0) || isdigit(0x7F) || isdigit(0x80) ||
      isdigit(0xFF))
    return 4;
  return 0;
}
