// FEATURES: libc.stdlib.mblen
// ORACLE: none
// UTF-8 multibyte behavior: the oracle's "C" locale rejects UTF-8; verified manually against docs/DESIGN.md §2 (UTF-8 in the only supported locale).
#include <stdlib.h>
int main(void) {
  if (mblen("\x7F", 1) != 1) return 1;
  if (mblen("\xC3\xA9", 2) != 2) return 2;      /* U+00E9 */
  if (mblen("\xE2\x82\xAC", 3) != 3) return 3;  /* U+20AC */
  if (mblen("\xF0\x9F\x98\x80", 4) != 4) return 4; /* U+1F600 */
  if (mblen("\xC3\xA9", 1) != -1) return 5;     /* incomplete */
  if (mblen("\xE2\x82", 2) != -1) return 6;     /* incomplete */
  if (mblen("\xC0\x80", 2) != -1) return 7;     /* overlong */
  if (mblen("\xED\xA0\x80", 3) != -1) return 8; /* surrogate */
  if (mblen("\xF4\x90\x80\x80", 4) != -1) return 9; /* > U+10FFFF */
  if (mblen("\xF8\x88\x80\x80\x80", 5) != -1) return 10; /* 5-byte form */
  if (mblen("", 1) != 0) return 11;
  return 0;
}
