// FEATURES: libc.ctype.iscntrl
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.4: the control-character set in the "C" locale is exactly
 * 0x00-0x1F plus 0x7F. Enumerate all 33 members and reject every neighbour. */
int main(void) {
  int c;
  for (c = 0x00; c <= 0x1F; c++)
    if (!iscntrl(c)) return 1;
  if (!iscntrl(0x7F)) return 2;
  if (iscntrl(0x20) || iscntrl(0x7E) || iscntrl(0x80) || iscntrl(0xFF) ||
      iscntrl(EOF))
    return 3;
  return 0;
}
