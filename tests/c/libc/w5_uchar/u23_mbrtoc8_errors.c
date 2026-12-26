// FEATURES: libc.uchar.mbrtoc8
// MODE: run
// EXIT: 0
// mbrtoc8: truncated and invalid sequences (C23 7.30.1.1.1).
#include <locale.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  char8_t c8 = 0;
  /* truncated two-byte sequence */
  if (mbrtoc8(&c8, "\xc3", 1, &ps) != (size_t)-2) return 1;
  /* invalid: lone continuation byte */
  ps = (mbstate_t){0};
  if (mbrtoc8(&c8, "\x80", 1, &ps) != (size_t)-1) return 2;
  /* invalid: 0xff */
  ps = (mbstate_t){0};
  if (mbrtoc8(&c8, "\xff", 1, &ps) != (size_t)-1) return 3;
  return 0;
}
