// asm/fp01: SSE double add/mul in assembly, results printed via integer conversion
// FEATURES: lang.type.double-arith lang.type.float-conv lang.expr.cast lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/fp01.s
// EXIT: 0
#include <stdio.h>
extern double asm_dadd(double a, double b);
extern double asm_dmul(double a, double b);
int main(void) {
  printf("%ld\n", (long)asm_dadd(1.25, 2.5));
  printf("%ld\n", (long)asm_dmul(1.5, 3.0));
  printf("%ld\n", (long)asm_dadd(0.5, 0.25));
  printf("%ld\n", (long)asm_dmul(-2.5, 4.0));
  return 0;
}
