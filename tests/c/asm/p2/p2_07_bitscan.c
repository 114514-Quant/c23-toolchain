// asm/p2/p2_07_bitscan.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_07.s
#include <stdio.h>
extern unsigned int p2_bsf(unsigned long v);
extern unsigned int p2_bsr(unsigned long v);
int main(void) {
  printf("%u\n", p2_bsf(0x10UL));
  printf("%u\n", p2_bsf(0x1000UL));
  printf("%u\n", p2_bsr(0x10000000UL));
  printf("%u\n", p2_bsr(0xffffffffUL));
  return 0;
}
