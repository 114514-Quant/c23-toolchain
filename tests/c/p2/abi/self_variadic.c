// p2/abi/self_variadic: variadic c23cc callee and caller, int/double/long double args
// FEATURES: lang.func.varargs lang.func.float-args lang.type.long-double
#include <stdarg.h>
#include <stdio.h>
static long vsum(int n, ...) {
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
static long vld(int n, ...) {
  va_list ap;
  va_start(ap, n);
  long double s = 0.0L;
  int i;
  for (i = 0; i < n; i++) s += va_arg(ap, long double);
  va_end(ap);
  return (long)s;
}
int main(void) {
  long a = vsum(6, 1, 2.0, 3, 4.0, 5, 6.0);
  long b = vsum(10, 1, 2.0, 3, 4.0, 5, 6.0, 7, 8.0, 9, 10.0);
  long c = vld(3, 1.0L, 2.0L, 3.0L);
  long d = vld(12, 1.0L, 2.0L, 3.0L, 4.0L, 5.0L, 6.0L, 7.0L, 8.0L, 9.0L, 10.0L, 11.0L, 12.0L);
  printf("%ld %ld %ld %ld %d\n", a, b, c, d, a + b + c + d == 160);
  return 0;
}
