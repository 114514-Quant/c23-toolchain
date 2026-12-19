// FEATURES: libc.ctype.iscntrl
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int want = (c < 0x20 || c == 0x7F);
    if (!!iscntrl(c) != want) return 1;
  }
  if (iscntrl(EOF)) return 2;
  if (!iscntrl(0) || !iscntrl(27) || !iscntrl(127)) return 3;
  if (iscntrl(' ') || iscntrl('a') || iscntrl(0x80) || iscntrl(0xFF)) return 4;
  return 0;
}
