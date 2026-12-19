// asm/p2/p2_05_bswap.c: assembler phase-2 e2e
// FEATURES: lang.func.definition lang.decl.storage-extern lang.decl.linkage-multi-tu lang.expr.call libc.stdio.printf
// FILES: aux/p2_05.s
#include <stdio.h>
extern unsigned int p2_bswap32(unsigned int v);
extern unsigned long p2_bswap64(unsigned long v);
int main(void) {
  printf("%u\n", p2_bswap32(0x12345678u));
  printf("%u\n", p2_bswap32(0x000000ffu));
  printf("%lu\n", p2_bswap64(0x0123456789abcdefUL));
  printf("%lu\n", p2_bswap64(1UL));
  return 0;
}
