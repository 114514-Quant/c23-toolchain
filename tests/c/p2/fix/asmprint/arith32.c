// p2/fix/asmprint/arith32: 32-bit arithmetic must print width-correct GPR names
//   (movl %edi, %eax, addl %edx, %ecx, imull $3, %ecx, %ecx, ...), so the
//   emitted .s assembles with GNU as / clang's integrated assembler.
// FEATURES: lang.expr.arith
#include <stdio.h>
int main(void) {
  int a = 7, b = 3;
  int c = a * b + 5;          /* imull */
  int d = a - b;              /* subl */
  int e = (a << 4) | (b & 1); /* shll, andl, orl */
  unsigned u = 0x80000000u;   /* movl $imm32 */
  u = u / 2;                  /* udiv -> shrl/shrl path or divl */
  printf("%d %d %d %d %u\n", c, d, e, a, u);
  return 0;
}
