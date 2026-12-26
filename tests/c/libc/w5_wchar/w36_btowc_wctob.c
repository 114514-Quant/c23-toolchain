// FEATURES: libc.wchar.btowc libc.wchar.wctob libc.wchar.WEOF
// MODE: run
// EXIT: 0
// ORACLE: any
/* C23 7.31.3.6/7.31.3.9: btowc maps the single-byte character (unsigned
 * char)c to its wide counterpart and WEOF to WEOF; wctob is the inverse. */
#include <stdio.h>
#include <wchar.h>
int main(void) {
  if (btowc('A') != (wint_t)L'A') return 1;
  if (btowc(0) != (wint_t)L'\0') return 2;
  if (btowc(0x7F) != (wint_t)0x7F) return 3;
  /* 0x80..0xFF are not single-byte characters in UTF-8 */
  if (btowc(0x80) != WEOF) return 4;
  if (btowc(EOF) != WEOF) return 5;
  if (wctob((wint_t)L'A') != 'A') return 6;
  if (wctob(WEOF) != EOF) return 7;
  if (wctob((wint_t)0x80) != EOF) return 8;
  if (wctob((wint_t)L'\0') != 0) return 9;
  printf("ok\n");
  return 0;
}
