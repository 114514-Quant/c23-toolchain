// FEATURES: libc.uchar.mbrtoc32
// MODE: run
// EXIT: 0
// ORACLE: any
// mbrtoc32: an encoding error sets errno to EILSEQ (C23 7.30.1.1.4).
#include <errno.h>
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char32_t c = 0;
  errno = 0;
  if (mbrtoc32(&c, "\xff", 1, &ps) != (size_t)-1) return 1;
  if (errno != EILSEQ) return 2;
  return 0;
}
