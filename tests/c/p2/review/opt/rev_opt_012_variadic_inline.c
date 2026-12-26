// CFLAGS: -O2
// ORACLE: any
// MODE: run
// FEATURES: lang.opt.o2 lang.opt.inline lang.func.varargs lang.expr.call
// Review: variadic machinery around inlining. A static variadic function is not an
// inlining candidate; printf arguments may be computed by inlined helpers, including
// dynamic width/precision.
#include <stdio.h>
#include <stdarg.h>
static int sq(int x) { return x * x; }
static int sum3(int a, int b, int c) { return a + b + c; }
static int vsum(int n, ...) {
  va_list ap;
  va_start(ap, n);
  int s = 0;
  for (int i = 0; i < n; i++) s += va_arg(ap, int);
  va_end(ap);
  return s;
}
static int vcopy(int n, ...) {
  va_list ap, bp;
  va_start(ap, n);
  va_copy(bp, ap);
  int s = va_arg(bp, int);
  for (int i = 1; i < n; i++) s += va_arg(ap, int);
  va_end(ap);
  va_end(bp);
  return s;
}
int main(void) {
  printf("%d %d %d\n", sq(2), sq(3), sum3(sq(1), 2, 3));
  printf("%*d|%s|\n", sq(2), 7, "x");
  printf("%d\n", vsum(4, 1, 2, 3, 4));
  printf("%d\n", vcopy(3, 10, 20, 30));
  printf("%d\n", vsum(2, sum3(1, 2, 3), sq(4)));
  return 0;
}
