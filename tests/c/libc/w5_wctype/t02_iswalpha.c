// FEATURES: libc.wctype.iswalpha
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: wide classification in the "C" locale. */
int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    if (!!iswalpha(c) != want) return 1;
  }
  if (iswalpha(WEOF)) return 2;
  wint_t highs[] = {0x80, 0xE9, 0x131, 0x1F600};
  for (int i = 0; i < 4; i++)
    if (iswalpha(highs[i])) return 3;
  if (!iswalpha(L'a') || !iswalpha(L'Z') || !iswalpha(L'm')) return 4;
  if (iswalpha(L'0') || iswalpha(L'9') || iswalpha(L'@') || iswalpha(L' ')) return 5;
  return 0;
}
