// asm/int02: subtraction and multiplication implemented in assembly
// FEATURES: lang.func.definition lang.expr.call lang.decl.linkage-multi-tu lang.expr.arith
// FILES: aux/int02.s
// EXIT: 0
#include <stdio.h>
extern int asm_sub3(int a, int b, int c);
extern int asm_mul32(int a, int b);
extern long asm_mul64(long a, long b);
int main(void) {
  printf("%d %d\n", asm_sub3(20, 3, 5), asm_sub3(0, -4, -6));
  printf("%d %d %d\n", asm_mul32(6, 7), asm_mul32(-3, 9), asm_mul32(-5, -8));
  printf("%ld %ld\n", asm_mul64(123456789L, 987654321L), asm_mul64(-123456789L, 9L));
  return 0;
}
