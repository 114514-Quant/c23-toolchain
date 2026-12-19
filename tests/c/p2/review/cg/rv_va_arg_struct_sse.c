// p2/review/cg/rv_va_arg_struct_sse: va_arg for an aggregate with one
// INTEGER and one SSE eightbyte must read the INTEGER part from the GP
// register save slot (gp_offset) and the SSE part from the XMM register
// save slot (fp_offset). The hand-written caller follows the real ABI:
// rdi=1, rsi=30, xmm0=12.0. Expected 30 + 12 = 42.
// FEATURES: libc.stdarg.va_arg lang.decl.struct lang.func.varargs
// FILES: aux/rv_va_arg_caller_sse.s
#include <stdarg.h>
#include <stdio.h>
struct SD { int i; double d; };
int vread2(long n, ...) {
  va_list ap;
  va_start(ap, n);
  struct SD s = va_arg(ap, struct SD);
  va_end(ap);
  return s.i + (int)s.d;
}
extern long drive(void);
int main(void) {
  printf("%ld\n", drive());
  return 0;
}
