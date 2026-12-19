// FEATURES: libc.ctype.isalnum libc.ctype.isalpha libc.ctype.isdigit
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.1: isalnum(c) is true exactly when isalpha(c) or isdigit(c) is
 * true (in the "C" locale). Checked over the whole 0..255 domain plus EOF. */
int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    if (!!isalnum(c) != (!!isalpha(c) || !!isdigit(c))) return 1;
  }
  if (!!isalnum(EOF) != (!!isalpha(EOF) || !!isdigit(EOF))) return 2;
  return 0;
}
