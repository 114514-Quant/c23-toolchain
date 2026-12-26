// FEATURES: libc.wctype.iswupper
// iswupper over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c >= 'A' && c <= 'Z');
    if (!!iswupper(c) != want) return 1;
  }
  if (iswupper(WEOF)) return 2;
  if (!iswupper('A') || !iswupper('Z')) return 3;
  if (iswupper('a') || iswupper('5') || iswupper('@')) return 4;
  return 0;
}
