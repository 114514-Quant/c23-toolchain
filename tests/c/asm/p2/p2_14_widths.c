// asm/p2/p2_14_widths.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_14.s
#include <stdio.h>
extern int p2_i;
extern void p2_lock_addl(int v);
extern int p2_xaddl(int v);
extern void p2_lock_subl(int v);
int main(void) {
  printf("%d\n", p2_i);
  p2_lock_addl(10);
  printf("%d\n", p2_i);
  printf("%d\n", p2_xaddl(5));
  printf("%d\n", p2_i);
  p2_lock_subl(3);
  printf("%d\n", p2_i);
  return 0;
}
