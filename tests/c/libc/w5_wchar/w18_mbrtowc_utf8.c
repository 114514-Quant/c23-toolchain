// FEATURES: libc.wchar.mbrtowc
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
  size_t r = mbrtowc(&wc, "\xC2\xA3", 2, &ps); /* U+00A3 */
  if (r != 2 || wc != 0xA3) return 1;
  r = mbrtowc(&wc, "\xE2\x82\xAC", 3, &ps); /* U+20AC */
  if (r != 3 || wc != 0x20AC) return 2;
  r = mbrtowc(&wc, "\xF0\x9F\x98\x80", 4, &ps); /* U+1F600 */
  if (r != 4 || wc != 0x1F600) return 3;
  r = mbrtowc(&wc, "A", 1, &ps);
  if (r != 1 || wc != L'A') return 4;
  r = mbrtowc(&wc, "\0", 1, &ps);
  if (r != 0 || wc != 0) return 5;
  return 0;
}
