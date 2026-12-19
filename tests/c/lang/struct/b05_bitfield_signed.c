// FEATURES: lang.decl.bitfield lang.type.int-conv
// ORACLE: any
#include <stdio.h>

struct S4 { int x : 4; };
struct U3 { unsigned x : 3; };

int main(void) {
  _Static_assert(sizeof(struct S4) == 4, "s4");
  _Static_assert(sizeof(struct U3) == 4, "u3");
  struct S4 s;
  s.x = -5; /* in range of 4-bit signed: reads back -5 */
  printf("%d\n", s.x);
  s.x = 7;
  printf("%d\n", s.x);
  struct U3 u;
  u.x = 0xFF; /* reduced modulo 2^3 */
  printf("%u\n", u.x);
  u.x = 6;
  u.x = u.x + 3; /* 9 mod 8 = 1 */
  printf("%u\n", u.x);
  return 0;
}
