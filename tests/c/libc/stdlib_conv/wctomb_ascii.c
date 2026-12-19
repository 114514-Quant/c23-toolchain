// FEATURES: libc.stdlib.wctomb
#include <stdlib.h>
#include <stddef.h>
int main(void) {
  char b[8];
  if (wctomb(b, L'A') != 1 || b[0] != 'A') return 1;
  if (wctomb(b, 0) != 1 || b[0] != 0) return 2;
  if (wctomb(0, L'A') != 0) return 3;   /* not state-dependent */
  if (wctomb(b, 0x110000) != -1) return 4; /* out of range in any encoding */
  return 0;
}
