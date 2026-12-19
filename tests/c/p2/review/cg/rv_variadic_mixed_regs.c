// p2/review/rv_variadic_mixed_regs: register assignment for a variadic call
// must follow the classified order of all arguments. Real ABI for
// vmix(1, s, 3.0, 4) with s = struct S2{long a,b}: rdi=1, rsi=s.a, rdx=s.b,
// xmm0=3.0, rcx=4. c23cc pushes s to the stack and shifts the remaining
// arguments, so the checksum differs.
// FEATURES: lang.func.varargs lang.func.struct-arg lang.func.float-args
// FILES: aux/rv_mixed_regs.s
#include <stdio.h>
struct S2 { long a, b; };
extern long vmix(long n, ...);
int main(void) {
  struct S2 s = { 1, 2 };
  printf("%ld\n", vmix(1, s, 3.0, 4L));
  return 0;
}
