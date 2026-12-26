// p2/abi/self_sret_mix: memory-class return with register and stack arguments
// FEATURES: lang.func.struct-ret-large lang.func.many-args
#include <stdio.h>
struct Big { long v[4]; };
static struct Big combo(long a1, long a2, long a3, long a4, long a5, long a6,
                        long a7, double d1, double d2, double d3) {
  struct Big r;
  r.v[0] = a1 + a2 + a3 + a4 + a5 + a6;
  r.v[1] = a7;
  r.v[2] = (long)(d1 + d2 + d3);
  r.v[3] = (long)(d1 * d2 * d3);
  return r;
}
int main(void) {
  struct Big r = combo(1, 2, 3, 4, 5, 6, 7, 8.0, 9.0, 10.0);
  printf("%ld %ld %ld %ld\n", r.v[0], r.v[1], r.v[2], r.v[3]);
  return 0;
}
