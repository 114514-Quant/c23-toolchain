// FEATURES: libc.ctype.tolower libc.ctype.toupper
// MODE: run
// EXIT: 0
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

/* C23 7.4.2.1/7.4.2.2: the case mappings are involutions on their domains
 * and idempotent everywhere: applying the opposite mapping after a mapping
 * never changes the result of the first mapping. Checked over 0..255+EOF. */
int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int lo = tolower(c), up = toupper(c);
    if (toupper(lo) != up) return 1;
    if (tolower(up) != lo) return 2;
  }
  if (toupper(tolower(EOF)) != toupper(EOF)) return 3;
  if (tolower(toupper(EOF)) != tolower(EOF)) return 4;
  return 0;
}
