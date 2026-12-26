// FEATURES: libc.wctype.towlower
// towlower over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    wint_t want = (c >= 'A' && c <= 'Z') ? c + ('a' - 'A') : c;
    if (towlower(c) != want) return 1;
  }
  if (towlower(WEOF) != WEOF) return 2;
  if (towlower('A') != 'a' || towlower('Z') != 'z') return 3;
  if (towlower('a') != 'a' || towlower('5') != '5' || towlower(0) != 0) return 4;
  return 0;
}
