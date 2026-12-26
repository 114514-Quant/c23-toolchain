// FEATURES: libc.wctype.iswalnum
// iswalnum over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    if (!!iswalnum(c) != want) return 1;
  }
  if (iswalnum(WEOF)) return 2;
  if (!iswalnum('a') || !iswalnum('Z') || !iswalnum('7')) return 3;
  if (iswalnum(' ') || iswalnum('@') || iswalnum('\n')) return 4;
  return 0;
}
