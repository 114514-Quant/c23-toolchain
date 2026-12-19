// asm/fp02: SSE double compare and min in assembly
// FEATURES: lang.type.double-arith lang.type.float-conv lang.expr.cast lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/fp02.s
// EXIT: 0
#include <stdio.h>
extern int asm_dcmp(double a, double b);
extern double asm_dmin(double a, double b);
int main(void) {
  printf("%d\n", asm_dcmp(2.5, 1.5));
  printf("%d\n", asm_dcmp(1.5, 2.5));
  printf("%d\n", asm_dcmp(3.0, 3.0));
  printf("%ld\n", (long)asm_dmin(3.5, 2.25));
  printf("%ld\n", (long)asm_dmin(-1.5, -2.5));
  return 0;
}
