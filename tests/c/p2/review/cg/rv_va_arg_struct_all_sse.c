// p2/review/cg/rv_va_arg_struct_all_sse: va_arg for an all-SSE aggregate
// must read both eightbytes from the XMM register save slots (fp_offset,
// two consecutive slots). The hand-written caller follows the real ABI:
// xmm0 = {10.0f, 20.0f}, xmm1 = {12.0f, 0.0f}. Expected 10+20+12+0 = 42.
// FEATURES: lang.func.varargs lang.func.struct-arg lang.func.float-args
// FILES: aux/rv_va_arg_caller_sse2.s
#include <stdarg.h>
#include <stdio.h>
struct F4 { float a, b, c, d; };
int vread4(long n, ...) {
  va_list ap;
  va_start(ap, n);
  struct F4 f = va_arg(ap, struct F4);
  va_end(ap);
  return (int)(f.a + f.b + f.c + f.d);
}
extern long drive(void);
int main(void) {
  printf("%ld\n", drive());
  return 0;
}
