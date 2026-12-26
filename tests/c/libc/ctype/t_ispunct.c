// FEATURES: libc.ctype.ispunct
// MODE: run
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int alnum = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    int want = (c >= 0x21 && c <= 0x7E) && !alnum;
    if (!!ispunct(c) != want) return 1;
  }
  if (ispunct(EOF)) return 2;
  if (!ispunct('!') || !ispunct('/') || !ispunct(':') || !ispunct('@') || !ispunct('[') || !ispunct('~')) return 3;
  if (ispunct('a') || ispunct('0') || ispunct(' ') || ispunct('\n')) return 4;
  return 0;
}
