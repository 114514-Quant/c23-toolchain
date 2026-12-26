// asm/sec03: .bss buffer defined in asm, filled by asm, read from C
// FEATURES: lang.func.definition lang.decl.linkage-multi-tu lang.expr.call lang.type.int-sizes
// FILES: aux/sec03.s
// EXIT: 0
#include <stdio.h>
extern char asm_buf[16];
extern void asm_fill(int n);
int main(void) {
  printf("%d\n", asm_buf[0]);
  asm_fill(5);
  asm_buf[5] = 0;
  printf("%s\n", asm_buf);
  asm_fill(3);
  asm_buf[3] = 0;
  printf("%s\n", asm_buf);
  return 0;
}
