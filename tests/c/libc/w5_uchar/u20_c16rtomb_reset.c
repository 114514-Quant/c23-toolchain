// FEATURES: libc.uchar.c16rtomb
// MODE: run
// EXIT: 0
// ORACLE: any
// c16rtomb: a null s resets the state and returns 1 (C23 7.30.1.1.3).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char buf[8];
  if (c16rtomb(0, (char16_t)'A', &ps) != 1) return 1;
  if (c16rtomb(buf, (char16_t)'B', &ps) != 1 || buf[0] != 'B') return 2;
  return 0;
}
