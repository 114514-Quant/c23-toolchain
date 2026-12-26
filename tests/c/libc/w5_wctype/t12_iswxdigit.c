// FEATURES: libc.wctype.iswxdigit
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: iswxdigit in the "C" locale: 0-9, A-F, a-f. */
int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    int want = (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || (c >= 'a' && c <= 'f');
    if (want != !!iswxdigit(c)) return 1;
  }
  if (!iswxdigit(L'0') || !iswxdigit(L'9') || !iswxdigit(L'a') || !iswxdigit(L'F') || !iswxdigit(L'f')) return 2;
  if (iswxdigit(L'g') || iswxdigit(L'x') || iswxdigit(L'/') || iswxdigit(L'_')) return 3;
  if (iswxdigit(WEOF)) return 4;
  return 0;
}
