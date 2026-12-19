// FEATURES: libc.uchar.mbrtoc8
// MODE: run
// EXIT: 0
// mbrtoc8: a multi-byte character is emitted as several char8_t units;
// the follow-up calls return (size_t)-3 (C23 7.30.1.1.1).
#include <locale.h>
#include <uchar.h>
int main(void) {
  setlocale(LC_CTYPE, "C.UTF-8"); /* UTF-8 multibyte encoding (see FIX-W5-TESTS) */
  mbstate_t ps = {0};
  char8_t c8 = 0;
  size_t r;
  /* U+00E9 = C3 A9: the first call consumes 2 bytes, stores C3 */
  r = mbrtoc8(&c8, "\xc3\xa9", 2, &ps);
  if (r != 2 || c8 != 0xC3) return 1;
  r = mbrtoc8(&c8, "", 0, &ps);
  if (r != (size_t)-3 || c8 != 0xA9) return 2;
  /* U+1F600 = F0 9F 98 80: four units */
  ps = (mbstate_t){0};
  r = mbrtoc8(&c8, "\xf0\x9f\x98\x80", 4, &ps);
  if (r != 4 || c8 != 0xF0) return 3;
  r = mbrtoc8(&c8, "", 0, &ps);
  if (r != (size_t)-3 || c8 != 0x9F) return 4;
  r = mbrtoc8(&c8, "", 0, &ps);
  if (r != (size_t)-3 || c8 != 0x98) return 5;
  r = mbrtoc8(&c8, "", 0, &ps);
  if (r != (size_t)-3 || c8 != 0x80) return 6;
  /* the state is initial again */
  if (mbrtoc8(&c8, "A", 1, &ps) != 1 || c8 != 0x41) return 7;
  return 0;
}
