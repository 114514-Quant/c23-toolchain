// asm/sec01: .data section label shared between asm and C
// FEATURES: lang.func.definition lang.decl.linkage-multi-tu lang.decl.storage-extern lang.expr.call
// FILES: aux/sec01.s
// EXIT: 0
#include <stdio.h>
extern long asm_counter;
extern void asm_bump(void);
extern long asm_read_counter(void);
int main(void) {
  printf("%ld\n", asm_read_counter());
  asm_bump();
  asm_bump();
  printf("%ld\n", asm_read_counter());
  asm_counter = 100;
  asm_bump();
  printf("%ld\n", asm_read_counter());
  return 0;
}
