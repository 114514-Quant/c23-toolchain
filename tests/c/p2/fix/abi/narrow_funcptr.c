// p2/fix/abi/narrow_funcptr: a call through a function pointer extends narrow
// integer arguments to the full 32-bit register exactly like a direct call
// (gcc 13 / clang fact standard). dirty sets %rdi to all ones first, so a
// 16-bit-only move would leave 0xffff in bits 16..31.
// FEATURES: lang.func.func-pointer-call lang.expr.call
#include <stdio.h>
__asm__(".text\n"
        ".globl raw16\n"
        "raw16:\n\tmovl %edi, %eax\n\tret\n"
        ".globl dirty\n"
        "dirty:\n\tmovq $-1, %rdi\n\tret\n");
int main(void) {
  extern unsigned raw16(unsigned short x);
  extern void dirty(void);
  unsigned (*p)(unsigned short) = raw16;
  volatile unsigned short g = 0xD83D;
  dirty();
  printf("%#x\n", p(g));
  return 0;
}
