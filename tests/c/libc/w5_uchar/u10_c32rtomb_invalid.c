// FEATURES: libc.uchar.c32rtomb
// MODE: run
// EXIT: 0
// ORACLE: any
// c32rtomb: surrogates and out-of-range values are encoding errors
// (C23 7.30.1.1.5: only scalar values can be converted).
#include <errno.h>
#include <uchar.h>
int main(void) {
  char buf[8];
  mbstate_t ps = {0};
  errno = 0;
  if (c32rtomb(buf, 0xD800, &ps) != (size_t)-1) return 1;
  if (errno != EILSEQ) return 2;
  errno = 0;
  if (c32rtomb(buf, 0xDFFF, &ps) != (size_t)-1) return 3;
  if (errno != EILSEQ) return 4;
  errno = 0;
  if (c32rtomb(buf, 0x110000, &ps) != (size_t)-1) return 5;
  if (errno != EILSEQ) return 6;
  /* the state is still usable for a valid conversion */
  if (c32rtomb(buf, 'A', &ps) != 1 || buf[0] != 'A') return 7;
  return 0;
}
