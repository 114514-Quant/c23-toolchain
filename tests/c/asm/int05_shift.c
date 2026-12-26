// asm/int05: shift operations (shl/sar/shr by %cl, shlq/shrq by immediate)
// FEATURES: lang.expr.shift lang.func.definition lang.decl.linkage-multi-tu
// FILES: aux/int05.s
// ORACLE: any
#include <stdio.h>
extern int asm_shl(int v, int n);
extern int asm_sar(int v, int n);
extern unsigned asm_shr(unsigned v, int n);
extern long asm_shl64(long v, int n);
extern unsigned long asm_shr64_imm(unsigned long v);
int main(void) {
  printf("%d %d\n", asm_shl(3, 4), asm_shl(1, 30));
  printf("%d %d\n", asm_sar(-64, 3), asm_sar(-1, 31));
  printf("%u %u\n", asm_shr(0x80000000u, 31), asm_shr(0xFFFFFFFu, 4));
  printf("%ld %lu\n", asm_shl64(1L, 62), asm_shr64_imm(0xF000000000000000UL));
  return 0;
}
