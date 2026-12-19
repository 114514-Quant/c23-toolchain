// p2/fix/abi/cg_va_exact_sse: a register-class aggregate whose SSE eightbytes
// exactly use up the remaining XMM registers (fp_offset 144 + 32 == 176) must
// still be taken from the register save area, not spilled to the overflow
// area.
// FEATURES: libc.stdarg.va_arg libc.stdarg.va_list lang.decl.struct lang.func.varargs lang.func.float-args
// FILES: aux/cg_va_exact_sse.s
#include <stdarg.h>
#include <stdio.h>
struct F4 { float a, b, c, d; };
int vread(long n, double d1, double d2, double d3, double d4, double d5, double d6, ...) {
  va_list ap;
  va_start(ap, d6);
  int s = (int)(d1 + d2 + d3 + d4 + d5 + d6);
  struct F4 f = va_arg(ap, struct F4);
  va_end(ap);
  return s + (int)(f.a + f.b + f.c + f.d);
}
extern long drive(void);
int main(void) {
  printf("%d\n", (int)drive());
  return 0;
}
