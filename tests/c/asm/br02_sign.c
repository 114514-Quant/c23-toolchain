// asm/br02: sign classification (negative / zero / positive)
// FEATURES: lang.stmt.if lang.expr.equality lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/br02.s
// ORACLE: any
#include <stdio.h>
extern int asm_sign(long v);
int main(void) {
  printf("%d %d %d\n", asm_sign(0), asm_sign(123), asm_sign(-45));
  return 0;
}
