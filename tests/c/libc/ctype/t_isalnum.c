// FEATURES: libc.ctype.isalnum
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
    int want = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    if (!!isalnum(c) != want) return 1;
  }
  if (isalnum(EOF)) return 2;
  if (!isalnum('a') || !isalnum('Z') || !isalnum('7')) return 3;
  if (isalnum(' ') || isalnum('@') || isalnum('\n') || isalnum(0)) return 4;
  return 0;
}
