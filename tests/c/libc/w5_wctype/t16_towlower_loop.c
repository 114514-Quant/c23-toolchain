// FEATURES: libc.wctype.towlower
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    wint_t want = (c >= L'A' && c <= L'Z') ? c + (L'a' - L'A') : c;
    if (towlower(c) != want) return 1;
  }
  return 0;
}
