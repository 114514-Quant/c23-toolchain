// p2/fix/asmprint/shifts: shift instructions must print the destination at
//   operand width and the count as %cl for variable shifts (shll %cl, %eax,
//   shrb %cl, %r8b, ...), so the emitted .s assembles with GNU as.
// FEATURES: lang.expr.shift
#include <stdio.h>
int main(void) {
  unsigned x = 0xdeadbeefu;
  int n = 8;
  unsigned a = x << n;        /* shll %cl, %eax */
  unsigned b = x >> 12;       /* shrl $12, %eax */
  long c = (long)x << 3;      /* shlq $3, %rax (from 32->64 move) */
  unsigned char by = 0xf0;
  unsigned char d = (unsigned char)(by >> 4); /* shrb */
  printf("%x %x %lx %x\n", a, b, c, d);
  return 0;
}
