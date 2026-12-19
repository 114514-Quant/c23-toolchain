// p2/review/cg/rv_variadic_struct_float_regs: an aggregate with one INTEGER
// and one SSE eightbyte passed to a variadic function goes in a GP register
// and an XMM register (rsi / xmm0 here). c23cc forces it to MEMORY.
// FEATURES: lang.decl.struct lang.func.varargs lang.func.struct-arg
// FILES: aux/rv_struct_float_regs.s
#include <stdio.h>
struct SD { int i; double d; };
extern int vsum(long n, ...);
int main(void) {
  struct SD s = { 30, 12.0 };
  printf("%d\n", vsum(1, s));
  return 0;
}
