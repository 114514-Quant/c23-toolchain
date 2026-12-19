// FEATURES: libc.ctype.tolower
// MODE: run
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int want = (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
    if (tolower(c) != want) return 1;
  }
  if (tolower(EOF) != EOF) return 2;
  if (tolower('A') != 'a' || tolower('Z') != 'z') return 3;
  if (tolower('a') != 'a' || tolower('5') != '5' || tolower('_') != '_') return 4;
  return 0;
}
