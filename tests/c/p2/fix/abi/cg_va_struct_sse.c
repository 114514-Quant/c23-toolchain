// p2/fix/abi/cg_va_struct_sse: va_arg for an aggregate with one INTEGER and
// one SSE eightbyte must read the INTEGER part from the GP register save slot
// (gp_offset) and the SSE part from the XMM register save slot (fp_offset).
// FEATURES: libc.stdarg.va_arg libc.stdarg.va_list lang.decl.struct lang.func.varargs lang.func.float-args
// FILES: aux/cg_va_struct_sse.s
#include <stdarg.h>
#include <stdio.h>
struct SD { int i; double d; };
int vread(long n, ...) {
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
