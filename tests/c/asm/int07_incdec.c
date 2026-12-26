// asm/int07: inc/dec and lea-based arithmetic
// FEATURES: lang.expr.arith lang.expr.incdec lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/int07.s
// ORACLE: any
#include <stdio.h>
extern int asm_inc(int a);
extern int asm_dec(int a);
extern long asm_lea_calc(long a, long b);
int main(void) {
  printf("%d %d\n", asm_inc(41), asm_dec(43));
  printf("%ld\n", asm_lea_calc(2, 5));
  return 0;
}
