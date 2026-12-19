// FEATURES: libc.ctype.isspace
// MODE: run
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int want = (c == ' ' || (c >= 0x09 && c <= 0x0D));
    if (!!isspace(c) != want) return 1;
  }
  if (isspace(EOF)) return 2;
  if (!isspace(' ') || !isspace('\t') || !isspace('\n') || !isspace('\v') || !isspace('\f') || !isspace('\r')) return 3;
  if (isspace('a') || isspace(0) || isspace(0x80)) return 4;
  return 0;
}
