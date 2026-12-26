// p2/abi/self_struct_stack: large structs on the stack mixed with scalars
// FEATURES: lang.func.struct-arg lang.func.many-args
#include <stdio.h>
struct Big { long v[4]; };
struct Mid { int a; double b; long c; };  /* 24 bytes: memory */
static long bsum(struct Big b, long k, double x) {
  return b.v[0] + b.v[1] + b.v[2] + b.v[3] + k + (long)x;
}
static long msum(struct Mid m, long k) { return m.a + (long)m.b + m.c + k; }
int main(void) {
  struct Big b = { { 1, 2, 3, 4 } };
  struct Mid m = { 1, 2.0, 3 };
  printf("%ld %ld %d\n", bsum(b, 10, 5.0), msum(m, 100), bsum(b, 10, 5.0) == 25);
  return 0;
}
