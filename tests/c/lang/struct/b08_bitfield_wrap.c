// FEATURES: lang.decl.bitfield lang.type.unsigned-wrap
// ORACLE: any
#include <stdio.h>
/* storing an out-of-range value in an unsigned bit-field wraps modulo 2^width */
struct N { unsigned a : 3; unsigned b : 5; };

int main(void) {
  struct N n;
  n.a = 7; n.b = 31;
  printf("%u %u\n", n.a, n.b);
  n.a = 8;  /* 8 % 8 == 0 */
  n.b = 32; /* 32 % 32 == 0 */
  printf("%u %u\n", n.a, n.b);
  n.a = 9;  /* 1 */
  n.b = 33; /* 1 */
  printf("%u %u\n", n.a, n.b);
  return 0;
}
