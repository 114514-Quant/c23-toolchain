// FEATURES: libc.ctype.isalpha libc.ctype.islower libc.ctype.isupper
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.1.2: isalpha(c) is true exactly when islower(c) or isupper(c) is
 * true (in the "C" locale). Checked over the whole 0..255 domain plus EOF. */
int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    if (!!isalpha(c) != (!!islower(c) || !!isupper(c))) return 1;
  }
  if (!!isalpha(EOF) != (!!islower(EOF) || !!isupper(EOF))) return 2;
  return 0;
}
