// p2/review/cg/rv_variadic_struct_gp_regs: a small aggregate passed to a
// variadic function must be classified and passed in INTEGER registers
// (psABI 3.2.3 step 5 applies to variadic calls too; only %al differs).
// GCC/clang pass struct S2{long a,b} in rsi/rdx here; c23cc forces the
// aggregate to MEMORY and pushes it on the stack, so the callee (which
// follows the real ABI) reads garbage.
// FEATURES: lang.func.varargs lang.func.struct-arg lang.decl.struct
// FILES: aux/rv_variadic_struct_gp_regs.s
#include <stdio.h>
struct S2 { long a, b; };
extern int vsum(long n, ...);
int main(void) {
  struct S2 s = { 40, 2 };
  int r = vsum(1, s);
  printf("%d\n", r);
  return 0;
}
