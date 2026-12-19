// asm/p2/p2_10_setalias.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_10.s
#include <stdio.h>
extern long p2_alias_fn(void);
extern long p2_direct_fn(void);
int main(void) {
  printf("%ld\n", p2_alias_fn());
  printf("%ld\n", p2_direct_fn());
  return 0;
}
