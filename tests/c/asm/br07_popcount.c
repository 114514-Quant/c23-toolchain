// asm/br07: population count loop
// FEATURES: lang.expr.bitwise lang.stmt.while lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/br07.s
// ORACLE: any
#include <stdio.h>
extern int asm_popcount(unsigned v);
int main(void) {
  printf("%d %d %d\n", asm_popcount(0), asm_popcount(0xFF), asm_popcount(0xDEADBEEF));
  return 0;
}
