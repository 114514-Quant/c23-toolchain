// p2/abi/xi_struct_mem: 32-byte struct passed in memory, stack integer after it
// FEATURES: lang.func.struct-arg lang.func.many-args
// FILES: aux/xi_struct_mem.s
#include <stdio.h>
struct Big { long v[4]; };
extern long bsum(struct Big b, long k, double x);
int main(void) {
  struct Big b = { { 1, 2, 3, 4 } };
  printf("%ld %d\n", bsum(b, 10, 5.0), bsum(b, 10, 5.0) == 25);
  return 0;
}
