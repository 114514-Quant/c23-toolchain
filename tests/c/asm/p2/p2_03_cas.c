// asm/p2/p2_03_cas.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_03.s
#include <stdio.h>
extern long p2_slot;
extern long p2_cas(long expect, long newv);
int main(void) {
  printf("%ld\n", p2_cas(0, 42));
  printf("%ld\n", p2_slot);
  printf("%ld\n", p2_cas(0, 99));
  printf("%ld\n", p2_slot);
  return 0;
}
