// FEATURES: libc.wctype.iswupper
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: iswupper in the "C" locale: exactly A-Z. */
int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    int want = (c >= 'A' && c <= 'Z');
    if (want != !!iswupper(c)) return 1;
  }
  if (!iswupper(L'A') || !iswupper(L'Z') || !iswupper(L'Q')) return 2;
  if (iswupper(L'a') || iswupper(L'z') || iswupper(L'5') || iswupper(L'@')) return 3;
  if (iswupper(0xC5) || iswupper(0x391)) return 4;
  if (iswupper(WEOF)) return 5;
  return 0;
}
