// p2/fix/abi/cg_va_struct_all_sse: va_arg for an all-SSE aggregate must read
// both eightbytes from consecutive XMM register save slots (fp_offset path).
// FEATURES: libc.stdarg.va_arg libc.stdarg.va_list lang.decl.struct lang.func.varargs lang.func.float-args
// FILES: aux/cg_va_struct_all_sse.s
#include <stdarg.h>
#include <stdio.h>
struct F4 { float a, b, c, d; };
int vread(long n, ...) {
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
