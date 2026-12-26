// FEATURES: libc.uchar.mbrtoc16
// MODE: run
// EXIT: 0
// mbrtoc16: BMP characters outside the basic range (C23 7.30.1.1.2,
// __STDC_UTF_16__).
#include <locale.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  char16_t c = 0;
  mbstate_t ps = {0};
  /* U+00E9 = C3 A9: two bytes, one char16_t */
  if (mbrtoc16(&c, "\xc3\xa9", 2, &ps) != 2 || c != 0xE9) return 1;
  ps = (mbstate_t){0};
  /* U+20AC = E2 82 AC: three bytes, one char16_t */
  if (mbrtoc16(&c, "\xe2\x82\xac", 3, &ps) != 3 || c != 0x20AC) return 2;
  ps = (mbstate_t){0};
  /* truncated: (size_t)-2 */
  c = 0;
  if (mbrtoc16(&c, "\xc3", 1, &ps) != (size_t)-2) return 3;
  ps = (mbstate_t){0};
  c = 0;
  if (mbrtoc16(&c, "\xe2\x82", 2, &ps) != (size_t)-2) return 4;
  /* invalid: (size_t)-1 */
  ps = (mbstate_t){0};
  if (mbrtoc16(&c, "\xff", 1, &ps) != (size_t)-1) return 5;
  ps = (mbstate_t){0};
  if (mbrtoc16(&c, "\x80", 1, &ps) != (size_t)-1) return 6;
  return 0;
}
