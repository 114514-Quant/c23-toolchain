// FEATURES: libc.ctype.tolower libc.ctype.toupper libc.ctype.isupper libc.ctype.islower
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.2.1/7.4.2.2: the case mappings are the identity outside their own
 * case class: tolower leaves every non-uppercase value unchanged and toupper
 * leaves every non-lowercase value unchanged. */
int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    if (!isupper(c) && tolower(c) != c) return 1;
    if (!islower(c) && toupper(c) != c) return 2;
  }
  if (tolower(EOF) != EOF || toupper(EOF) != EOF) return 3;
  return 0;
}
