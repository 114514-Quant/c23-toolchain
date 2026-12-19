// p2/fix/abi/cg_va_struct_gp: va_arg for a small aggregate whose eightbytes
// arrived in GP registers must read them from the register save area
// (gp_offset path), not from the overflow area.
// FEATURES: libc.stdarg.va_arg libc.stdarg.va_list lang.decl.struct lang.func.varargs
// FILES: aux/cg_va_struct_gp.s
#include <stdarg.h>
#include <stdio.h>
struct S2 { long a, b; };
int vread(long n, ...) {
  va_list ap;
  va_start(ap, n);
  struct S2 s = va_arg(ap, struct S2);
  va_end(ap);
  return (int)(s.a * 100 + s.b);
}
extern long drive(void);
int main(void) {
  printf("%ld\n", drive());
  return 0;
}
