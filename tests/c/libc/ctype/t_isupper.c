// FEATURES: libc.ctype.isupper
// MODE: run
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int want = (c >= 'A' && c <= 'Z');
    if (!!isupper(c) != want) return 1;
  }
  if (isupper(EOF)) return 2;
  if (!isupper('A') || !isupper('Z')) return 3;
  if (isupper('a') || isupper('5') || isupper('@')) return 4;
  return 0;
}
