// FEATURES: libc.ctype.isdigit
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.5: the digit set is exactly '0'-'9' (0x30-0x39). Enumerate all
 * 10 members and reject the neighbours ':' and '/'. */
int main(void) {
  int c;
  for (c = '0'; c <= '9'; c++)
    if (!isdigit(c)) return 1;
  if (isdigit('/') || isdigit(':') || isdigit('O') || isdigit('o') ||
      isdigit(0) || isdigit(0x7F) || isdigit(0x80) || isdigit(EOF))
    return 2;
  return 0;
}
