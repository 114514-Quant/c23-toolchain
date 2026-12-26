// p2/fix/abi/narrow_reg_s8: a signed char argument passed in a register is
// sign-extended to the full 32-bit register (gcc 13 / clang fact standard).
// clean zeroes %rdi first, so a low-byte-only move would leave 0 in bits 8..31
// and the callee would read 0xfd instead of 0xfffffffd.
// FEATURES: lang.expr.call lang.type.int-conv
#include <stdio.h>
__asm__(".text\n"
        ".globl raws8\n"
        "raws8:\n\tmovl %edi, %eax\n\tret\n"
        ".globl clean\n"
        "clean:\n\txorl %edi, %edi\n\tret\n");
extern unsigned raws8(signed char x);
extern void clean(void);
volatile signed char h = -3;
int main(void) {
  clean();
  printf("%#x\n", raws8(h));
  return 0;
}
