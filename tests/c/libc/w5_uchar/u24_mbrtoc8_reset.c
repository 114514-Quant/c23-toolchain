// FEATURES: libc.uchar.mbrtoc8
// MODE: run
// EXIT: 0
// ORACLE: any
// mbrtoc8: a null s resets the conversion state (C23 7.30.1.1.1).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char8_t c8 = 0;
  if (mbrtoc8(&c8, "B", 1, &ps) != 1) return 1;
  if (mbrtoc8(&c8, 0, 0, &ps) != 0) return 2;
  if (mbrtoc8(&c8, "C", 1, &ps) != 1 || c8 != 0x43) return 3;
  return 0;
}
