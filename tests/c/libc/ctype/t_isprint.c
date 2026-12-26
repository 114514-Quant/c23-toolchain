// FEATURES: libc.ctype.isprint
// MODE: run
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int want = (c >= 0x20 && c <= 0x7E);
    if (!!isprint(c) != want) return 1;
  }
  if (isprint(EOF)) return 2;
  if (!isprint(' ') || !isprint('~')) return 3;
  if (isprint(31) || isprint(127) || isprint(0x80)) return 4;
  return 0;
}
