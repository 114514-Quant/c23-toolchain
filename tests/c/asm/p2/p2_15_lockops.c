// asm/p2/p2_15_lockops.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_15.s
#include <stdio.h>
extern long p2_flags;
extern void p2_or(long v);
extern void p2_and(long v);
extern void p2_xor(long v);
int main(void) {
  printf("%ld\n", p2_flags);
  p2_or(0x0F);
  printf("%ld\n", p2_flags);
  p2_and(0xFF);
  printf("%ld\n", p2_flags);
  p2_xor(0x30);
  printf("%ld\n", p2_flags);
  return 0;
}
