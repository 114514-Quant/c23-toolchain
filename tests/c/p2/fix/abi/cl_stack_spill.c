// p2/fix/abi/cl_stack_spill: when the six INTEGER argument registers are
// already used by scalar arguments, a small aggregate argument of a variadic
// call is passed on the stack (all-or-nothing, psABI 3.2.3 step 5). The callee
// reads the six scalars from %rdi..%r9 and the two struct eightbytes from the
// first stack slots.
// FEATURES: lang.func.varargs lang.func.struct-arg lang.func.many-args
// FILES: aux/cl_stack_spill.s
#include <stdio.h>
struct S2 { long a, b; };
extern long f6(long a1, long a2, long a3, long a4, long a5, long a6, ...);
int main(void) {
  struct S2 s = { 7, 8 };
  printf("%ld\n", f6(1, 2, 3, 4, 5, 6, s));
  return 0;
}
