// FEATURES: libc.uchar.mbrtoc32
// MODE: run
// EXIT: 0
// ORACLE: any
// mbrtoc32: a null s resets the conversion state (C23 7.30.1.1.4).
#include <uchar.h>
int main(void) {
  mbstate_t ps = {0};
  char32_t c = 0;
  if (mbrtoc32(&c, "B", 1, &ps) != 1) return 1;
  /* s == NULL: reset request, returns 0 */
  if (mbrtoc32(&c, 0, 0, &ps) != 0) return 2;
  /* the state is initial again: a fresh conversion works */
  if (mbrtoc32(&c, "C", 1, &ps) != 1 || c != 'C') return 3;
  if (mbrtoc32(0, 0, 0, &ps) != 0) return 4;
  if (mbrtoc32(&c, "D", 1, &ps) != 1 || c != 'D') return 5;
  return 0;
}
