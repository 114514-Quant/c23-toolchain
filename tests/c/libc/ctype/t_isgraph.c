// FEATURES: libc.ctype.isgraph
// MODE: run
#include <ctype.h>

/* EOF is not defined by <ctype.h>; keep these tests self-contained. */
#ifndef EOF
#define EOF (-1)
#endif

int main(void) {
  int c;
  for (c = 0; c < 256; c++) {
    int want = (c >= 0x21 && c <= 0x7E);
    if (!!isgraph(c) != want) return 1;
  }
  if (isgraph(EOF)) return 2;
  if (!isgraph('~') || !isgraph('!')) return 3;
  if (isgraph(' ') || isgraph('\t') || isgraph(0) || isgraph(127)) return 4;
  return 0;
}
