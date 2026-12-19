// FEATURES: libc.wctype.iswgraph
// MODE: run
// EXIT: 0
// ORACLE: any
#include <wctype.h>

/* C23 7.30.2: iswgraph in the "C" locale: printing characters except space. */
int main(void) {
  for (wint_t c = 0; c < 128; c++) {
    int want = (c > 0x20 && c < 0x7F);
    if (!!iswgraph(c) != want) return 1;
  }
  if (!iswgraph(L'~') || !iswgraph(L'0') || !iswgraph(L'!')) return 2;
  if (iswgraph(L' ') || iswgraph(0x1F) || iswgraph(0x7F) || iswgraph(0)) return 3;
  if (iswgraph(0x80) || iswgraph(0x2029)) return 4;
  if (iswgraph(WEOF)) return 5;
  return 0;
}
