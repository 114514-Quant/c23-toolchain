// FEATURES: libc.uchar.c8rtomb
// MODE: run
// EXIT: 0
// ORACLE: any
// c8rtomb: invalid UTF-8 units are encoding errors (C23 7.30.1.1.1).
#include <errno.h>
#include <uchar.h>
int main(void) {
  char buf[8];
  mbstate_t ps = {0};
  /* a lone continuation byte */
  errno = 0;
  if (c8rtomb(buf, (char8_t)0x80, &ps) != (size_t)-1) return 1;
  if (errno != EILSEQ) return 2;
  /* 0xff cannot start a sequence */
  errno = 0;
  if (c8rtomb(buf, (char8_t)0xFF, &ps) != (size_t)-1) return 3;
  if (errno != EILSEQ) return 4;
  /* the state is reset: a valid conversion works */
  if (c8rtomb(buf, (char8_t)'A', &ps) != 1 || buf[0] != 'A') return 5;
  return 0;
}
