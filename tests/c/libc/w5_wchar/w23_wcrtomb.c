// FEATURES: libc.wchar.wcrtomb
// MODE: run
// EXIT: 0
// ORACLE: any
#include <locale.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  char buf[16];
  if (wcrtomb(buf, L'A', &ps) != 1 || buf[0] != 'A') return 1;
  if (wcrtomb(buf, 0xA3, &ps) != 2) return 2;
  if ((unsigned char)buf[0] != 0xC2 || (unsigned char)buf[1] != 0xA3) return 3;
  if (wcrtomb(buf, 0x20AC, &ps) != 3) return 4;
  if (wcrtomb(buf, 0x1F600, &ps) != 4) return 5;
  if (wcrtomb(buf, L'\0', &ps) != 1 || buf[0] != '\0') return 6;
  /* s == NULL: reset request, one byte for the initial shift state */
  if (wcrtomb(NULL, L'A', &ps) != 1) return 7;
  printf("ok\n");
  return 0;
}
