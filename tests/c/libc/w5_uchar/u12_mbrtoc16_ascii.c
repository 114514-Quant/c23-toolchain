// FEATURES: libc.uchar.mbrtoc16
// MODE: run
// EXIT: 0
// ORACLE: any
// mbrtoc16: ASCII characters, one byte per char16_t (C23 7.30.1.1.2).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char16_t c = 0;
  if (mbrtoc16(&c, "A", 1, &ps) != 1 || c != 0x41) return 1;
  if (mbrtoc16(&c, "z", 1, &ps) != 1 || c != 0x7A) return 2;
  /* the null character: returns 0 */
  c = 0xFFFF;
  if (mbrtoc16(&c, "", 1, &ps) != 0 || c != 0) return 3;
  return 0;
}
