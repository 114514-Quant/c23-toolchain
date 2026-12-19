// FEATURES: libc.ctype.isalpha
// MODE: run
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int want = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    if (!!isalpha(c) != want) return 1;
  }
  if (isalpha(EOF)) return 2;
  if (!isalpha('Q') || !isalpha('q')) return 3;
  if (isalpha('5') || isalpha('_') || isalpha(' ')) return 4;
  return 0;
}
