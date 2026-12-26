// FEATURES: libc.stdlib.mbtowc
#include <stdlib.h>
#include <stddef.h>
int main(void) {
  wchar_t wc = 0x1234;
  if (mbtowc(&wc, "A", 1) != 1 || wc != 65) return 1;
  if (mbtowc(0, "A", 1) != 1) return 2;
  if (mbtowc(0, 0, 0) != 0) return 3;   /* not state-dependent */
  wc = 0x1234;
  if (mbtowc(&wc, "", 1) != 0 || wc != 0) return 4;
  if (mbtowc(&wc, "\x80", 1) != -1) return 5; /* invalid lead byte */
  return 0;
}
