// asm/br04: iterative fibonacci in assembly
// FEATURES: lang.stmt.for lang.expr.arith lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/br04.s
// ORACLE: any
#include <stdio.h>
extern long asm_fib(int n);
int main(void) {
  printf("%ld %ld %ld %ld\n", asm_fib(0), asm_fib(1), asm_fib(10), asm_fib(20));
  return 0;
}
