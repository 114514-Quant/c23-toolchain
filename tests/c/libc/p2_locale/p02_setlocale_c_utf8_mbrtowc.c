// FEATURES: libc.locale.setlocale libc.locale.LC_CTYPE libc.wchar.mbrtowc
// MODE: run
// EXIT: 0
// ORACLE: gcc
// "C.UTF-8" (and the glibc spelling "C.utf8") must be accepted: our only
// locale already uses the UTF-8 multibyte encoding, so selecting it leaves
// the same locale in place.  The return value is only checked for
// non-null: glibc answers "C.UTF-8" here, this library answers "C".
#include <locale.h>
#include <wchar.h>

int main(void) {
  if (setlocale(LC_CTYPE, "C.UTF-8") == 0) return 1;
  mbstate_t ps = {0};
  wchar_t wc;
  /* UTF-8 multibyte sequences decode correctly after the selection */
  if (mbrtowc(&wc, "\xC2\xA3", 2, &ps) != 2 || wc != 0xA3) return 2;   /* U+00A3 */
  if (mbrtowc(&wc, "\xE2\x82\xAC", 3, &ps) != 3 || wc != 0x20AC) return 3; /* U+20AC */
  if (mbrtowc(&wc, "\xF0\x9F\x98\x80", 4, &ps) != 4 || wc != 0x1F600) return 4; /* U+1F600 */
  if (mbrtowc(&wc, "A", 1, &ps) != 1 || wc != L'A') return 5;
  /* the other accepted spelling selects the same locale */
  if (setlocale(LC_CTYPE, "C.utf8") == 0) return 6;
  if (mbrtowc(&wc, "\xE2\x82\xAC", 3, &ps) != 3 || wc != 0x20AC) return 7;
  return 0;
}
