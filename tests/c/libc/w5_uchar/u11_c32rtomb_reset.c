// FEATURES: libc.uchar.c32rtomb
// MODE: run
// EXIT: 0
// ORACLE: any
// c32rtomb: a null s resets the state and returns 1 (C23 7.30.1.1.5).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char buf[8];
  if (c32rtomb(0, 'A', &ps) != 1) return 1;
  /* the state is initial again */
  if (c32rtomb(buf, 'B', &ps) != 1 || buf[0] != 'B') return 2;
  return 0;
}
