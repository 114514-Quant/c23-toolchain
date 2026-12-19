// FEATURES: libc.uchar.c16rtomb
// MODE: run
// EXIT: 0
// ORACLE: any
// c16rtomb: ASCII characters encode as one byte (C23 7.30.1.1.3).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char buf[8];
  if (c16rtomb(buf, (char16_t)'A', &ps) != 1 || buf[0] != 'A') return 1;
  /* the null character: one zero byte */
  if (c16rtomb(buf, 0, &ps) != 1 || buf[0] != 0) return 2;
  if (c16rtomb(buf, (char16_t)'~', &ps) != 1 || buf[0] != '~') return 3;
  return 0;
}
