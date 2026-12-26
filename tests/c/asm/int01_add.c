// asm/int01: 32-bit and 64-bit integer addition implemented in assembly
// FEATURES: lang.func.definition lang.expr.call lang.decl.linkage-multi-tu lang.type.int-sizes
// FILES: aux/int01.s
// EXIT: 0
#include <stdio.h>
extern int asm_add32(int a, int b);
extern long asm_add64(long a, long b);
int main(void) {
  printf("%d %d %d\n", asm_add32(2, 3), asm_add32(-7, 7), asm_add32(-1, -2));
  printf("%ld %ld\n", asm_add64(1000000000L, 1000000000L), asm_add64(-5L, 3L));
  return 0;
}
