// FEATURES: libc.uchar.mbrtoc8
// MODE: run
// EXIT: 0
// ORACLE: any
// mbrtoc8: ASCII characters, one byte per char8_t (C23 7.30.1.1.1).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char8_t c8 = 0;
  if (mbrtoc8(&c8, "A", 1, &ps) != 1 || c8 != 0x41) return 1;
  if (mbrtoc8(&c8, "z", 1, &ps) != 1 || c8 != 0x7A) return 2;
  /* the null character: returns 0 */
  c8 = 0xFF;
  if (mbrtoc8(&c8, "", 1, &ps) != 0 || c8 != 0) return 3;
  return 0;
}
