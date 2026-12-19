// asm/p2/p2_06_popcnt.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_06.s
#include <stdio.h>
extern unsigned int p2_popcnt(unsigned long v);
extern unsigned int p2_popcnt32(unsigned int v);
int main(void) {
  printf("%u\n", p2_popcnt(0UL));
  printf("%u\n", p2_popcnt(0xffUL));
  printf("%u\n", p2_popcnt(0xffffffffffffffffUL));
  printf("%u\n", p2_popcnt32(0x10101010u));
  return 0;
}
