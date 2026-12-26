// p2/abi/xi_struct_sret: 32-byte struct returned via hidden sret pointer (clang callee)
// FEATURES: lang.func.struct-ret-large
// FILES: aux/xi_struct_sret.s
#include <stdio.h>
struct Big { long v[4]; };
extern struct Big bmake(long a, long b, long c, long d, double x);
int main(void) {
  struct Big r = bmake(1, 2, 3, 4, 0.0);
  printf("%ld %ld %ld %ld\n", r.v[0], r.v[1], r.v[2], r.v[3]);
  return 0;
}
