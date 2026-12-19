// asm/br03: sum of 1..n computed by an assembly loop
// FEATURES: lang.stmt.while lang.expr.arith lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/br03.s
// ORACLE: any
#include <stdio.h>
extern long asm_sum(long n);
int main(void) {
  printf("%ld %ld %ld\n", asm_sum(0), asm_sum(10), asm_sum(100));
  return 0;
}
