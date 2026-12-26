// FEATURES: libc.uchar.mbrtoc32
// MODE: run
// EXIT: 0
// mbrtoc32: complete and truncated UTF-8 sequences (C23 7.30.1.1.4).
// The multibyte encoding is UTF-8 (C23 7.30.1p1, __STDC_UTF_32__).
#include <locale.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  char32_t c = 0;
  /* U+00E9 = C3 A9, U+20AC = E2 82 AC, U+1F600 = F0 9F 9A 80 */
  if (mbrtoc32(&c, "\xc3\xa9", 2, &ps) != 2 || c != 0xE9) return 1;
  ps = (mbstate_t){0};
  if (mbrtoc32(&c, "\xe2\x82\xac", 3, &ps) != 3 || c != 0x20AC) return 2;
  ps = (mbstate_t){0};
  if (mbrtoc32(&c, "\xf0\x9f\x98\x80", 4, &ps) != 4 || c != 0x1F600) return 3;
  /* truncated sequences: (size_t)-2, nothing is stored */
  c = 0;
  ps = (mbstate_t){0};
  if (mbrtoc32(&c, "\xc3", 1, &ps) != (size_t)-2 || c != 0) return 4;
  c = 0;
  ps = (mbstate_t){0};
  if (mbrtoc32(&c, "\xe2\x82", 2, &ps) != (size_t)-2) return 5;
  c = 0;
  ps = (mbstate_t){0};
  if (mbrtoc32(&c, "\xf0\x9f\x98", 3, &ps) != (size_t)-2) return 6;
  /* nmax smaller than the character: (size_t)-2 */
  ps = (mbstate_t){0};
  if (mbrtoc32(&c, "\xe2\x82\xac", 2, &ps) != (size_t)-2) return 7;
  return 0;
}
