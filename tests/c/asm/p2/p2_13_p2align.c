// asm/p2/p2_13_p2align.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_13.s
#include <stdio.h>
extern char p2_byte;
extern long p2_aligned;
int main(void) {
  printf("%d\n", (int)(((unsigned long)&p2_aligned) & 15UL));
  printf("%ld\n", p2_aligned);
  return 0;
}
