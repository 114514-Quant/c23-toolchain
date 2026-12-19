// p2/abi/xi_variadic_caller: c23cc variadic callee, clang-compiled caller
// FEATURES: lang.func.varargs lang.func.float-args
// FILES: aux/xi_caller_varargs.s
#include <stdio.h>
#include <stdarg.h>
extern long run(void);
long vsum(int n, ...) {
  va_list ap;
  va_start(ap, n);
  long s = 0;
  int i;
  for (i = 0; i < n; i++) {
    if (i % 2) s += (long)va_arg(ap, double);
    else s += va_arg(ap, int);
  }
  va_end(ap);
  return s;
}
int main(void) {
  long r = run();
  printf("%ld %d\n", r, r == 2421);
  return 0;
}
