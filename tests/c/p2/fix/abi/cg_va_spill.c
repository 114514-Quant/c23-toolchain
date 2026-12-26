// p2/fix/abi/cg_va_spill: va_arg for a register-class aggregate when the GP
// registers are exhausted (gp_offset == 48) must fall back to the overflow
// area as a whole (all-or-nothing), aligned and advancing by the rounded size.
// FEATURES: libc.stdarg.va_arg libc.stdarg.va_list lang.decl.struct lang.func.varargs
// FILES: aux/cg_va_spill.s
#include <stdarg.h>
#include <stdio.h>
struct S2 { long a, b; };
long vread(long a1, long a2, long a3, long a4, long a5, long a6, ...) {
  va_list ap;
  va_start(ap, a6);
  long s = a1 + a2 + a3 + a4 + a5 + a6;
  struct S2 p = va_arg(ap, struct S2);
  va_end(ap);
  return s * 100 + p.a * 10 + p.b;
}
extern long drive(void);
int main(void) {
  printf("%ld\n", drive());
  return 0;
}
