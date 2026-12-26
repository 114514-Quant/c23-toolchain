// p2/fix/abi/narrow_stack_s16: a short argument passed on the stack (7th
// integer argument) occupies a full 8-byte slot whose low 32 bits hold the
// sign-extended value (gcc 13 / clang fact standard); a 16-bit-only store
// would leave 0 in bits 16..31 and the callee would read 0xfffd.
// FEATURES: lang.expr.call lang.func.many-args
#include <stdio.h>
__asm__(".text\n"
        ".globl stks16\n"
        "stks16:\n\tmovl 8(%rsp), %eax\n\tret\n");
int main(void) {
  extern unsigned stks16(long a1, long a2, long a3, long a4, long a5, long a6,
                         short x);
  volatile short h = -3;
  printf("%#x\n", stks16(1, 2, 3, 4, 5, 6, h));
  return 0;
}
