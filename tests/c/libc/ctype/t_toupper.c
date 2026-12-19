// FEATURES: libc.ctype.toupper
// MODE: run
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int want = (c >= 'a' && c <= 'z') ? c - ('a' - 'A') : c;
    if (toupper(c) != want) return 1;
  }
  if (toupper(EOF) != EOF) return 2;
  if (toupper('a') != 'A' || toupper('z') != 'Z') return 3;
  if (toupper('A') != 'A' || toupper('5') != '5' || toupper('@') != '@') return 4;
  return 0;
}
