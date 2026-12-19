// p2/review/cg/rv_va_arg_struct_gp: a variadic callee compiled against the
// real ABI reads a small aggregate argument from the register save area
// (gp_offset), because the caller passed it in rsi/rdx. The hand-written
// caller below follows the real ABI. c23cc's va_arg for aggregates reads
// the overflow area instead, so it returns garbage.
// Expected: 42*100 + 7 = 4207.
// FEATURES: libc.stdarg.va_arg lang.decl.struct lang.func.varargs
// FILES: aux/rv_va_arg_caller.s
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
