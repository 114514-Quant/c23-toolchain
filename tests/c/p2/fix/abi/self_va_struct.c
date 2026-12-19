// p2/fix/abi/self_va_struct: a pure-c23cc variadic call passing a small
// aggregate: the caller classifies it into INTEGER registers and the callee
// reads it back from the register save area via va_arg (gp_offset path), then
// a following long argument from the next GP slot.
// FEATURES: libc.stdarg.va_arg libc.stdarg.va_list lang.decl.struct lang.func.varargs lang.func.struct-arg
#include <stdarg.h>
#include <stdio.h>
struct S2 { long a, b; };
int vread(long n, ...) {
  va_list ap;
  va_start(ap, n);
  struct S2 s = va_arg(ap, struct S2);
  long m = va_arg(ap, long);
  va_end(ap);
  return (int)(s.a * 100 + s.b + m);
}
int main(void) {
  struct S2 s = { 40, 2 };
  printf("%d\n", vread(1, s, 5L));
  return 0;
}
