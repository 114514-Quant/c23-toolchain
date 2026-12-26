// p2/abi/xi_sret_stack: sret return combined with register and stack arguments
// FEATURES: lang.func.struct-ret-large lang.func.many-args
// FILES: aux/xi_sret_stack.s
#include <stdio.h>
struct Vec { double x, y; };
struct Big { long v[4]; };
extern struct Big combo(struct Vec s, long a1, long a2, long a3, long a4,
                        long a5, long a6, long a7, double d1, double d2);
int main(void) {
  struct Vec s = { 1.5, 2.5 };
  struct Big r = combo(s, 1, 2, 3, 4, 5, 6, 7, 8.0, 9.0);
  printf("%ld %ld %ld %ld\n", r.v[0], r.v[1], r.v[2], r.v[3]);
  return 0;
}
