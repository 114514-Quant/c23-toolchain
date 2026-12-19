// asm/p2/p2_09_namedsec.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_09.s
#include <stdio.h>
extern long p2_sec_val;
extern long p2_sec_get(void);
int main(void) {
  printf("%ld\n", p2_sec_get());
  printf("%ld\n", p2_sec_val);
  p2_sec_val = 1234;
  printf("%ld\n", p2_sec_get());
  return 0;
}
