// FEATURES: libc.uchar.mbrtoc8
// MODE: run
// EXIT: 0
// ORACLE: none
// mbrtoc8: UTF-8 multibyte -> char8_t (UTF-8 code units), C23 7.30.1.1.
#include <uchar.h>
int main(void) {
  char8_t c8 = 0;
  size_t r;
  mbstate_t ps = {0};
  /* ASCII: one byte, one unit */
  r = mbrtoc8(&c8, "A", 1, &ps);
  if (r != 1 || c8 != 0x41) return 1;
  /* U+00E9 = C3 A9: first call consumes 2 bytes, stores the first unit */
  r = mbrtoc8(&c8, "\xc3\xa9", 2, &ps);
  if (r != 2 || c8 != 0xc3) return 2;
  /* next call stores the second unit without consuming input */
  r = mbrtoc8(&c8, 0, 0, &ps);
  if (r != (size_t)-3 || c8 != 0xa9) return 3;
  /* incomplete sequence */
  r = mbrtoc8(&c8, "\xc3", 1, &ps);
  if (r != (size_t)-2) return 4;
  return 0;
}
