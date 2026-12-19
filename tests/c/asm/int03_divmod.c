// asm/int03: signed division and remainder (truncation toward zero)
// FEATURES: lang.expr.div-mod lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/int03.s
// ORACLE: any
#include <stdio.h>
extern int asm_div(int a, int b);
extern int asm_mod(int a, int b);
int main(void) {
  printf("%d %d %d\n", asm_div(17, 5), asm_div(-17, 5), asm_div(17, -5));
  printf("%d %d %d\n", asm_mod(17, 5), asm_mod(-17, 5), asm_mod(-17, -5));
  return 0;
}
