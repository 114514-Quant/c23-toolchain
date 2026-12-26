// asm/br06: Collatz step count (odd/even branching)
// FEATURES: lang.stmt.while lang.expr.bitwise lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/br06.s
// ORACLE: any
#include <stdio.h>
extern long asm_collatz(long n);
int main(void) {
  printf("%ld %ld %ld\n", asm_collatz(1), asm_collatz(3), asm_collatz(27));
  return 0;
}
