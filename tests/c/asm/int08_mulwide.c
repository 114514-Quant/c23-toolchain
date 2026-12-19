// asm/int08: 128-bit product, high half (mulq / one-operand imulq)
// FEATURES: lang.type.uac lang.type.int-sizes lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/int08.s
// ORACLE: any
#include <stdio.h>
extern unsigned long asm_mulhi(unsigned long a, unsigned long b);
extern long asm_imulhi(long a, long b);
int main(void) {
  printf("%lu %lu %lu\n", asm_mulhi(18446744073709551615UL, 18446744073709551615UL),
         asm_mulhi(2, 3), asm_mulhi(1UL << 32, 1UL << 32));
  printf("%lu\n", asm_mulhi(1UL << 63, 2));
  printf("%ld %ld\n", asm_imulhi(-1L, -1L), asm_imulhi(1L << 62, 4L));
  return 0;
}
