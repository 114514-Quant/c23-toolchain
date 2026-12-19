// FEATURES: libc.wctype.iswxdigit
// iswxdigit over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
    if (!!iswxdigit(c) != want) return 1;
  }
  if (iswxdigit(WEOF)) return 2;
  if (!iswxdigit('0') || !iswxdigit('9') || !iswxdigit('a') || !iswxdigit('F')) return 3;
  if (iswxdigit('g') || iswxdigit('/') || iswxdigit(':')) return 4;
  return 0;
}
