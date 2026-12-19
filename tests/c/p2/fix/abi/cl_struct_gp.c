// p2/fix/abi/cl_struct_gp: a small aggregate passed to a variadic function is
// classified and passed in INTEGER registers (psABI 3.2.3 step 5 applies to
// variadic calls too; only %al differs). The callee follows the real ABI and
// reads the two eightbytes from %rsi/%rdx.
// FEATURES: lang.func.varargs lang.func.struct-arg lang.decl.struct
// FILES: aux/cl_struct_gp.s
#include <stdio.h>
struct S2 { long a, b; };
extern int vsum(long n, ...);
int main(void) {
  struct S2 s = { 40, 2 };
  printf("%d\n", vsum(1, s));
  return 0;
}
