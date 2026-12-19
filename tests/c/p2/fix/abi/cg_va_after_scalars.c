// p2/fix/abi/cg_va_after_scalars: after scalar va_arg reads have advanced
// gp_offset and fp_offset, a following register-class aggregate is read from
// the correct (advanced) register save slots.
// FEATURES: libc.stdarg.va_arg libc.stdarg.va_list lang.decl.struct lang.func.varargs
// FILES: aux/cg_va_after_scalars.s
#include <stdarg.h>
#include <stdio.h>
struct S2 { long a, b; };
int vread(int a, int b, ...) {
  va_list ap;
  va_start(ap, b);
  int i = va_arg(ap, int);
  double d = va_arg(ap, double);
  struct S2 s = va_arg(ap, struct S2);
  va_end(ap);
  return a + b + i + (int)d + (int)(s.a + s.b);
}
extern long drive(void);
int main(void) {
  printf("%d\n", (int)drive());
  return 0;
}
