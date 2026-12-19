// FEATURES: libc.uchar.c32rtomb
// MODE: run
// EXIT: 0
// ORACLE: any
// c32rtomb: ASCII characters encode as one byte (C23 7.30.1.1.5).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char buf[8];
  if (c32rtomb(buf, 'A', &ps) != 1 || buf[0] != 'A') return 1;
  if (c32rtomb(buf, 'z', &ps) != 1 || buf[0] != 'z') return 2;
  /* the null character: one zero byte, state reset */
  if (c32rtomb(buf, 0, &ps) != 1 || buf[0] != 0) return 3;
  if (c32rtomb(buf, 'Q', &ps) != 1 || buf[0] != 'Q') return 4;
  return 0;
}
