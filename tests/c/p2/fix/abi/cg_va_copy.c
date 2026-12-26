// p2/fix/abi/cg_va_copy: va_copy snapshot test.
// FEATURES: libc.stdarg.va_copy libc.stdarg.va_arg libc.stdarg.va_list lang.decl.struct lang.func.varargs
#include <stdarg.h>
#include <stdio.h>
struct S2 { long a, b; };
int vread(long n, ...) {
  va_list ap, ap2;
  va_start(ap, n);
  va_copy(ap2, ap);
  long x = va_arg(ap, long);
  struct S2 s = va_arg(ap2, struct S2);
  va_end(ap2);
  va_end(ap);
  return (int)(s.a * 100 + s.b + x);
}
int main(void) {
  struct S2 s = { 40, 2 };
  printf("%d\n", vread(1, 9L, s));
  return 0;
}
