// FEATURES: libc.wchar.mbrtowc libc.wchar.mbsinit
// MODE: run
// EXIT: 0
// ORACLE: none
#include <stddef.h>
#include <wchar.h>

int main(void) {
  mbstate_t ps;
  wchar_t wc;
  size_t r;

  /* two-byte UTF-8: U+00E9 (é) = C3 A9 */
  ps = (mbstate_t){0};
  r = mbrtowc(&wc, "\xc3\xa9", 2, &ps);
  if (r != 2 || wc != 0xe9) return 1;
  if (!mbsinit(&ps)) return 2;

  /* three-byte sequence: U+20AC (€) = E2 82 AC */
  ps = (mbstate_t){0};
  r = mbrtowc(&wc, "\xe2\x82\xac", 3, &ps);
  if (r != 3 || wc != 0x20ac) return 3;

  /* four-byte sequence: U+1F600 = F0 9F 98 80 */
  ps = (mbstate_t){0};
  r = mbrtowc(&wc, "\xf0\x9f\x98\x80", 4, &ps);
  if (r != 4 || wc != 0x1f600) return 4;

  /* incomplete sequence: (size_t)-2, nothing stored */
  wc = 0;
  ps = (mbstate_t){0};
  r = mbrtowc(&wc, "\xc3", 1, &ps);
  if (r != (size_t)-2) return 5;
  if (wc != 0) return 6;
  /* completing the sequence with the next call */
  r = mbrtowc(&wc, "\xa9", 1, &ps);
  if (r != 1 || wc != 0xe9) return 7;
  if (!mbsinit(&ps)) return 8;

  /* invalid sequences */
  ps = (mbstate_t){0};
  r = mbrtowc(&wc, "\xff", 1, &ps);
  if (r != (size_t)-1) return 9;
  r = mbrtowc(&wc, "\x80", 1, &ps);
  if (r != (size_t)-1) return 10;   /* lone continuation byte */
  r = mbrtowc(&wc, "\xc3", 1, &ps);
  if (r != (size_t)-2) return 11;   /* incomplete */
  r = mbrtowc(&wc, "\xff", 1, &ps);
  if (r != (size_t)-1) return 12;   /* cannot continue after error */
  return 0;
}
