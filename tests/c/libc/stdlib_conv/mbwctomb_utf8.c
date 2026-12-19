// FEATURES: libc.stdlib.mbtowc libc.stdlib.wctomb
// ORACLE: none
// UTF-8 multibyte behavior: the oracle's "C" locale rejects UTF-8; verified manually against docs/DESIGN.md §2 (UTF-8 in the only supported locale).
#include <stdlib.h>
#include <stddef.h>
int main(void) {
  wchar_t wc;
  char b[8];
  if (mbtowc(&wc, "\xC3\xA9", 2) != 2 || wc != 0xE9) return 1;
  if (mbtowc(&wc, "\xE2\x82\xAC", 3) != 3 || wc != 0x20AC) return 2;
  if (mbtowc(&wc, "\xF0\x9F\x98\x80", 4) != 4 || wc != 0x1F600) return 3;
  if (mbtowc(&wc, "\xE2\x82", 2) != -1) return 4;   /* incomplete */
  if (mbtowc(&wc, "\xED\xA0\x80", 3) != -1) return 5; /* surrogate */
  if (mbtowc(&wc, "\xF4\x90\x80\x80", 4) != -1) return 6; /* > U+10FFFF */
  if (wctomb(b, 0xE9) != 2 || b[0] != (char)0xC3 || b[1] != (char)0xA9) return 7;
  if (wctomb(b, 0x20AC) != 3 || b[0] != (char)0xE2 || b[1] != (char)0x82 || b[2] != (char)0xAC) return 8;
  if (wctomb(b, 0x1F600) != 4) return 9;
  if (wctomb(b, 0x10FFFF) != 4 || b[0] != (char)0xF4 || b[1] != (char)0x8F || b[2] != (char)0xBF || b[3] != (char)0xBF) return 10;
  if (wctomb(b, 0xD800) != -1) return 11;  /* surrogate: no UTF-8 encoding */
  if (wctomb(b, 0x80) != 2 || b[0] != (char)0xC2 || b[1] != (char)0x80) return 12;
  return 0;
}
