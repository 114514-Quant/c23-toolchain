// p2/fix/abi/self_va_named_struct: a small aggregate as a NAMED parameter of a
// variadic function follows the normal classification (INTEGER registers) on
// both the caller and the callee side, and va_start starts the variadic
// offsets past it.
// FEATURES: libc.stdarg.va_arg libc.stdarg.va_list lang.decl.struct lang.func.varargs lang.func.struct-arg
#include <stdarg.h>
#include <stdio.h>
struct P { long a, b; };
long idv(long n, struct P p, ...) {
  va_list ap;
  va_start(ap, p);
  long m = va_arg(ap, long);
  va_end(ap);
  return p.a * 100 + p.b + n + m;
}
int main(void) {
  struct P p = { 3, 4 };
  printf("%ld\n", idv(1, p, 6L));
  return 0;
}
