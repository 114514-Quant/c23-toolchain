// FEATURES: libc.ctype.isxdigit
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.12: the hexadecimal-digit set is exactly '0'-'9', 'A'-'F' and
 * 'a'-'f'. Enumerate all 22 members and reject the neighbours. */
int main(void) {
  int c;
  for (c = '0'; c <= '9'; c++)
    if (!isxdigit(c)) return 1;
  for (c = 'A'; c <= 'F'; c++)
    if (!isxdigit(c)) return 2;
  for (c = 'a'; c <= 'f'; c++)
    if (!isxdigit(c)) return 3;
  if (isxdigit('@') || isxdigit('G') || isxdigit('`') || isxdigit('g') ||
      isxdigit(' ') || isxdigit(0x7F) || isxdigit(0x80) || isxdigit(EOF))
    return 4;
  return 0;
}
