// FEATURES: libc.stdlib.mblen
/* ASCII and invalid-sequence behavior: identical in the "C" locale and in UTF-8. */
#include <stdlib.h>
int main(void) {
  if (mblen("A", 1) != 1) return 1;
  if (mblen("", 1) != 0) return 2;      /* the null character */
  if (mblen("abc", 3) != 1) return 3;
  if (mblen("abc", 1) != 1) return 4;
  if (mblen(0, 0) != 0) return 5;       /* not state-dependent */
  if (mblen("\x80", 1) != -1) return 6; /* invalid lead byte */
  if (mblen("\xC3", 1) != -1) return 7; /* incomplete */
  return 0;
}
