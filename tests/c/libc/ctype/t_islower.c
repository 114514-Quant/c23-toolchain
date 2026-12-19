// FEATURES: libc.ctype.islower
// MODE: run
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int want = (c >= 'a' && c <= 'z');
    if (!!islower(c) != want) return 1;
  }
  if (islower(EOF)) return 2;
  if (!islower('a') || !islower('z')) return 3;
  if (islower('A') || islower('0') || islower('_')) return 4;
  return 0;
}
