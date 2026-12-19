// FEATURES: libc.wctype.iswgraph
// iswgraph over the pinned range 0..127 (C locale) and WEOF.
#include <wctype.h>

int main(void) {
  wint_t c;
  for (c = 0; c < 128; c++) {
    int want = (c >= 0x21 && c <= 0x7E);
    if (!!iswgraph(c) != want) return 1;
  }
  if (iswgraph(WEOF)) return 2;
  if (!iswgraph('~') || !iswgraph('!')) return 3;
  if (iswgraph(' ') || iswgraph('\t') || iswgraph(0) || iswgraph(127)) return 4;
  return 0;
}
