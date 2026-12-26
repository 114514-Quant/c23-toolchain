// FEATURES: libc.uchar.mbrtoc32 libc.uchar.c32rtomb
// MODE: run
// EXIT: 0
// ORACLE: any
// mbrtoc32 + c32rtomb round-trip over ASCII (C23 7.30.1.1.4/5).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char32_t c;
  char buf[8];
  int i;
  for (i = 0x20; i < 0x7F; i++) {
    if (mbrtoc32(&c, (const char *)&i, 1, &ps) != 1) return 1;
    if (c != (char32_t)i) return 2;
    if (c32rtomb(buf, c, &ps) != 1) return 3;
    if (buf[0] != (char)i) return 4;
  }
  return 0;
}
