// FEATURES: libc.uchar.mbrtoc32
// MODE: run
// EXIT: 0
// mbrtoc32: a multi-byte character fed one byte per call (C23 7.30.1.1.4).
#include <locale.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  char32_t c = 0;
  size_t r;
  /* U+20AC = E2 82 AC: the first two calls are incomplete */
  r = mbrtoc32(&c, "\xe2", 1, &ps);
  if (r != (size_t)-2) return 1;
  r = mbrtoc32(&c, "\x82", 1, &ps);
  if (r != (size_t)-2) return 2;
  /* the completing call consumed one byte */
  r = mbrtoc32(&c, "\xac", 1, &ps);
  if (r != 1 || c != 0x20AC) return 3;
  /* the state is initial again */
  if (mbrtoc32(&c, "A", 1, &ps) != 1 || c != 'A') return 4;
  return 0;
}
