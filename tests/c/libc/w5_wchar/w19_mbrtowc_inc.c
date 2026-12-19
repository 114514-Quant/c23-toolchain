// FEATURES: libc.wchar.mbrtowc libc.wchar.mbsinit
// MODE: run
// EXIT: 0
// ORACLE: any
#include <locale.h>
#include <stdio.h>
#include <wchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  wchar_t wc;
  /* a three-byte character fed one byte at a time */
  if (mbrtowc(&wc, "\xE2", 1, &ps) != (size_t)-2) return 1;
  if (mbsinit(&ps)) return 2;
  if (mbrtowc(&wc, "\x82", 1, &ps) != (size_t)-2) return 3;
  if (mbrtowc(&wc, "\xAC", 1, &ps) != 1) return 4;
  if (wc != 0x20AC) return 5;
  if (!mbsinit(&ps)) return 6;
  /* a four-byte character fed in two pieces */
  if (mbrtowc(&wc, "\xF0\x9F", 2, &ps) != (size_t)-2) return 7;
  if (mbrtowc(&wc, "\x98\x80", 2, &ps) != 2) return 8;
  if (wc != 0x1F600) return 9;
  printf("ok\n");
  return 0;
}
