// p2/fix/abi/cl_mixed_order: register assignment for a variadic call follows
// the classified order of all arguments. Real ABI for vmix(1, s, 3.0, 4) with
// s = struct S2{long a,b}: rdi=1, rsi=s.a, rdx=s.b, xmm0=3.0, rcx=4.
// The callee computes 1000*rdi + 100*rsi + 10*rdx + (int)xmm0 + rcx = 1127.
// FEATURES: lang.func.varargs lang.func.struct-arg lang.func.float-args
// FILES: aux/cl_mixed_order.s
#include <stdio.h>
struct S2 { long a, b; };
extern long vmix(long n, ...);
int main(void) {
  struct S2 s = { 1, 2 };
  printf("%ld\n", vmix(1, s, 3.0, 4L));
  return 0;
}
