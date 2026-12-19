// asm/fp03: int<->double conversions in assembly (cvtsi2sd / cvttsd2si)
// FEATURES: lang.type.float-conv lang.type.double-arith lang.expr.cast lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/fp03.s
// ORACLE: any
// EXIT: 0
#include <stdio.h>
extern long asm_i2d2i(int x);
extern long asm_d2i(double d);
int main(void) {
  printf("%ld\n", asm_i2d2i(21));
  printf("%ld\n", asm_i2d2i(-5));
  printf("%ld\n", asm_d2i(9.99));
  printf("%ld\n", asm_d2i(-7.5));
  return 0;
}
