// FEATURES: libc.ctype.isdigit
// MODE: run
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int want = (c >= '0' && c <= '9');
    if (!!isdigit(c) != want) return 1;
  }
  if (isdigit(EOF)) return 2;
  if (!isdigit('0') || !isdigit('9')) return 3;
  if (isdigit('a') || isdigit('/') || isdigit(':') || isdigit(-2)) return 4;
  return 0;
}
