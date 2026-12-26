// FEATURES: libc.uchar.mbrtoc16
// MODE: run
// EXIT: 0
// ORACLE: any
// mbrtoc16: a null s resets the conversion state (C23 7.30.1.1.2).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char16_t c = 0;
  if (mbrtoc16(&c, "B", 1, &ps) != 1) return 1;
  if (mbrtoc16(&c, 0, 0, &ps) != 0) return 2;
  if (mbrtoc16(&c, "C", 1, &ps) != 1 || c != 0x43) return 3;
  return 0;
}
