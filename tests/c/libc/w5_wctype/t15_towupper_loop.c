// FEATURES: libc.wctype.towupper
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    wint_t want = (c >= L'a' && c <= L'z') ? c - (L'a' - L'A') : c;
    if (towupper(c) != want) return 1;
  }
  if (towupper(WEOF) != WEOF) return 2;
  return 0;
}
