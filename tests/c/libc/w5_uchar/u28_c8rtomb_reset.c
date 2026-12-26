// FEATURES: libc.uchar.c8rtomb
// MODE: run
// EXIT: 0
// ORACLE: any
// c8rtomb: a null s resets the state and returns 1 (C23 7.30.1.1.1).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char buf[8];
  if (c8rtomb(0, (char8_t)'A', &ps) != 1) return 1;
  if (c8rtomb(buf, (char8_t)'B', &ps) != 1 || buf[0] != 'B') return 2;
  return 0;
}
