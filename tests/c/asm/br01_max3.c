// asm/br01: max of three values via conditional branches
// FEATURES: lang.stmt.if lang.expr.relational lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/br01.s
// ORACLE: any
#include <stdio.h>
extern int asm_max3(int a, int b, int c);
int main(void) {
  printf("%d %d %d %d\n", asm_max3(1, 2, 3), asm_max3(3, 2, 1),
         asm_max3(2, 3, 1), asm_max3(-5, -2, -9));
  return 0;
}
