// p2/fix/asmprint/asm_ext32: extended asm with 32-bit register operands must
//   print width-correct names (movl %edi, %eax, addl %edx, %ecx, ...), so the
//   emitted .s assembles with GNU as.
// FEATURES: lang.gnu.asm-extended
#include <stdio.h>
int main(void) {
  int a = 21, b = 2, c = 0;
  __asm__ ("movl %1, %0\n\t"
           "addl %2, %0"
           : "=r"(c) : "r"(a), "r"(b));
  long l = 1000, m = 0;
  __asm__ ("movq %1, %0\n\t"
           "imulq $-3, %0"
           : "=r"(m) : "r"(l));
  short s = 300, t = 0;
  __asm__ ("movw %1, %0\n\t"
           "negw %0"
           : "=r"(t) : "r"(s));
  printf("%d %ld %d\n", c, m, t);
  return 0;
}
