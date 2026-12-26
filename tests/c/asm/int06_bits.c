// asm/int06: bitwise operations (and/or/xor/not/neg)
// FEATURES: lang.expr.bitwise lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/int06.s
// ORACLE: any
#include <stdio.h>
extern int asm_and(int a, int b);
extern int asm_or(int a, int b);
extern int asm_xor(int a, int b);
extern int asm_not(int a);
extern int asm_neg(int a);
int main(void) {
  printf("%d %d %d\n", asm_and(0xFF, 0x0F), asm_or(0xF0, 0x0F), asm_xor(0xFF, 0x0F));
  printf("%d %d\n", asm_not(0), asm_not(5));
  printf("%d %d\n", asm_neg(7), asm_neg(-7));
  return 0;
}
