// asm/p2/p2_04_xchg.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_04.s
#include <stdio.h>
extern long p2_box;
extern long p2_swap(long v);
int main(void) {
  p2_box = 11;
  printf("%ld\n", p2_swap(22));
  printf("%ld\n", p2_box);
  printf("%ld\n", p2_swap(33));
  printf("%ld\n", p2_box);
  return 0;
}
