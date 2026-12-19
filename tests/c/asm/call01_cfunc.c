// asm/call01: assembly function calls a C function
// FEATURES: lang.func.definition lang.decl.linkage-multi-tu lang.expr.call lang.expr.arith
// FILES: aux/call01.s
// EXIT: 0
#include <stdio.h>
extern long asm_use_helper(long x);
long c_helper(long x) { return x * 3; }
int main(void) {
  printf("%ld\n", asm_use_helper(5));
  printf("%ld\n", asm_use_helper(0));
  printf("%ld\n", asm_use_helper(-4));
  return 0;
}
