// FEATURES: libc.ctype.isgraph libc.ctype.isprint
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.6/7.4.1.8: isgraph(c) is true exactly when isprint(c) is true and
 * c is not the space character. Checked over 0..255 plus EOF. */
int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    if (!!isgraph(c) != (!!isprint(c) && c != ' ')) return 1;
  }
  if (!!isgraph(EOF) != (!!isprint(EOF) && 0)) return 2;
  if (!isprint(' ') || isgraph(' ')) return 3;
  return 0;
}
