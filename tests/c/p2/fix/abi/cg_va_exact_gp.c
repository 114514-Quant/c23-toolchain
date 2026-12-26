// p2/fix/abi/cg_va_exact_gp: a register-class aggregate whose eightbytes
// exactly use up the remaining GP registers (gp_offset 32 + 16 == 48) must
// still be taken from the register save area, not spilled to the overflow
// area.
// FEATURES: libc.stdarg.va_arg libc.stdarg.va_list lang.decl.struct lang.func.varargs
// FILES: aux/cg_va_exact_gp.s
#include <stdarg.h>
#include <stdio.h>
struct S2 { long a, b; };
long vread(long a1, long a2, long a3, long a4, ...) {
  va_list ap;
  va_start(ap, a4);
  long s = a1 + a2 + a3 + a4;
  struct S2 p = va_arg(ap, struct S2);
  va_end(ap);
  return s * 100 + p.a * 10 + p.b;
}
extern long drive(void);
int main(void) {
  printf("%ld\n", drive());
  return 0;
}
