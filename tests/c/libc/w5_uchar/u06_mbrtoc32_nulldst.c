// FEATURES: libc.uchar.mbrtoc32
// MODE: run
// ORACLE: any
// EXIT: 0
// mbrtoc32: a null pc32 is allowed, the character is still consumed
// (C23 7.30.1.1.4).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  if (mbrtoc32(0, "A", 1, &ps) != 1) return 1;
  if (mbrtoc32(0, "B", 1, &ps) != 1) return 2;
  /* the state is initial after each single-byte character */
  if (mbrtoc32(0, "C", 1, &ps) != 1) return 3;
  return 0;
}
