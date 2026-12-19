// FEATURES: libc.ctype.ispunct libc.ctype.isgraph libc.ctype.isalnum
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.9: ispunct(c) is true exactly when isgraph(c) is true and c is
 * not an alphanumeric character. Checked over 0..255 plus EOF. */
int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    if (!!ispunct(c) != (!!isgraph(c) && !isalnum(c))) return 1;
  }
  if (!!ispunct(EOF) != 0) return 2;
  return 0;
}
