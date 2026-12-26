// FEATURES: libc.wchar.btowc libc.wchar.wctob
// MODE: run
// EXIT: 0
// ORACLE: any
#include <stdio.h>
#include <wchar.h>
int main(void) {
  /* btowc: single-byte to wide, initial shift state */
  if (btowc('A') != (wint_t)L'A') return 1;
  if (btowc(0) != (wint_t)0) return 2;
  if (btowc(EOF) != WEOF) return 3;
  /* multi-byte encodings are not single bytes */
  if (btowc(0x80) != WEOF) return 4;
  if (btowc(0xff) != WEOF) return 5;
  /* wctob: inverse */
  if (wctob((wint_t)L'A') != 'A') return 6;
  if (wctob(WEOF) != EOF) return 7;
  if (wctob((wint_t)0x1f600) != EOF) return 8; /* not a single byte */
  return 0;
}
