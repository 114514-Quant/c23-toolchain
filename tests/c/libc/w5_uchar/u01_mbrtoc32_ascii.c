// FEATURES: libc.uchar.mbrtoc32
// MODE: run
// EXIT: 0
// ORACLE: any
// mbrtoc32: ASCII characters, one byte each (C23 7.30.1.1.4).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char32_t c = 0;
  if (mbrtoc32(&c, "A", 1, &ps) != 1 || c != 'A') return 1;
  if (mbrtoc32(&c, "z", 1, &ps) != 1 || c != 'z') return 2;
  /* the null character: returns 0, stores the null char32_t */
  c = 0xFFFFFFFFu;
  if (mbrtoc32(&c, "", 1, &ps) != 0 || c != 0) return 3;
  /* the state is the initial state again */
  if (mbrtoc32(&c, "Q", 1, &ps) != 1 || c != 'Q') return 4;
  return 0;
}
