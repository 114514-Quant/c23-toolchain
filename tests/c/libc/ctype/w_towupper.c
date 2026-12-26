// FEATURES: libc.wctype.towupper
// towupper over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    if (towupper(c) != ((c >= 'a' && c <= 'z') ? c - ('a' - 'A') : c)) return 1;
  }
  if (towupper(WEOF) != WEOF) return 2;
  if (towupper('a') != 'A' || towupper('z') != 'Z') return 3;
  if (towupper('A') != 'A' || towupper('5') != '5' || towupper(0) != 0) return 4;
  return 0;
}
