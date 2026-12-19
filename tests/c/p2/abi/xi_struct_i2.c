// p2/abi/xi_struct_i2: 8-byte struct (one INTEGER eightbyte) via clang callee
// FEATURES: lang.func.struct-arg lang.func.struct-ret
// FILES: aux/xi_struct_i2.s
#include <stdio.h>
struct I2 { int a, b; };
extern struct I2 i2add(struct I2 x, struct I2 y);
extern long i2sum(struct I2 x, long k);
int main(void) {
  struct I2 x = { 1, 2 }, y = { 10, 20 };
  struct I2 r = i2add(x, y);
  printf("%d %d %ld %d\n", r.a, r.b, i2sum(x, 100), i2sum(x, 100) == 103);
  return 0;
}
