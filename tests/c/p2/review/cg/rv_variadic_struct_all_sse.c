// p2/review/cg/rv_variadic_struct_all_sse: an all-SSE aggregate passed to a
// variadic function must go in two XMM registers (xmm0/xmm1 here).
// c23cc forces it to MEMORY and pushes it on the stack.
// FEATURES: lang.decl.struct lang.func.varargs lang.func.struct-arg
// FILES: aux/rv_struct_all_sse.s
#include <stdio.h>
struct F4 { float a, b, c, d; };
extern int vsum4(long n, ...);
int main(void) {
  struct F4 s = { 10.0f, 20.0f, 12.0f, 0.0f };
  printf("%d\n", vsum4(1, s));
  return 0;
}
