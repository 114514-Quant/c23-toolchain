// FEATURES: libc.ctype.isxdigit
// MODE: run
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int want = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
    if (!!isxdigit(c) != want) return 1;
  }
  if (isxdigit(EOF)) return 2;
  if (!isxdigit('0') || !isxdigit('9') || !isxdigit('A') || !isxdigit('F') || !isxdigit('a') || !isxdigit('f')) return 3;
  if (isxdigit('g') || isxdigit('G') || isxdigit('/') || isxdigit(':')) return 4;
  return 0;
}
