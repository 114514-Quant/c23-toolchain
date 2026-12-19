// FEATURES: libc.ctype.isblank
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
    int want = (c == ' ' || c == '\t');
    if (!!isblank(c) != want) return 1;
  }
  if (isblank(EOF)) return 2;
  if (!isblank(' ') || !isblank('\t')) return 3;
  if (isblank('\n') || isblank('x') || isblank(0)) return 4;
  return 0;
}
