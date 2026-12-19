// asm/p2/p2_11_localsym.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_11.s
#include <stdio.h>
extern long p2_local_test(void);
int main(void) {
  printf("%ld\n", p2_local_test());
  return 0;
}
