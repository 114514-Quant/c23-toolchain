// FEATURES: libc.ctype.iscntrl
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.4: iscntrl in the "C" locale is true for the control characters
 * 0x00-0x1F and 0x7F: 33 characters. 0x80-0xFF are not control characters in
 * the "C" locale. */
int main(void) {
  int n = 0, c;
  for (c = 0; c < 256; c++)
    if (iscntrl(c)) n++;
  if (n != 33) return 1;
  if (iscntrl(EOF)) return 2;
  if (!iscntrl(0) || !iscntrl(0x01) || !iscntrl(0x1F) || !iscntrl(0x7F))
    return 3;
  if (iscntrl(' ') || iscntrl(0x20) || iscntrl(0x7E) || iscntrl('a') ||
      iscntrl(0x80) || iscntrl(0xFF))
    return 4;
  return 0;
}
