// asm/int04: unsigned division and remainder
// FEATURES: lang.type.uac lang.expr.div-mod lang.decl.linkage-multi-tu
// FILES: aux/int04.s
// ORACLE: any
#include <stdio.h>
extern unsigned asm_udiv(unsigned a, unsigned b);
extern unsigned asm_umod(unsigned a, unsigned b);
extern unsigned long asm_udiv64(unsigned long a, unsigned long b);
int main(void) {
  printf("%u %u\n", asm_udiv(4294967295u, 10u), asm_udiv(100u, 7u));
  printf("%u %u\n", asm_umod(4294967295u, 10u), asm_umod(100u, 7u));
  printf("%lu\n", asm_udiv64(1000000000000UL, 7UL));
  return 0;
}
