// FEATURES: lang.func.varargs lang.func.many-args lang.func.float-args
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* 6 int args and 6 double args interleaved: both classes spill to the stack */
static void both(int n, ...) {
  va_list ap;
  int si = 0;
  double sd = 0.0;
  va_start(ap, n);
  for (int i = 0; i < n; i++) {
    si += va_arg(ap, int);
    sd += va_arg(ap, double);
  }
  va_end(ap);
  printf("%d %d\n", si, (int)sd);
}

int main(void) {
  both(6, 1, 1.0, 2, 2.0, 3, 3.0, 4, 4.0, 5, 5.0, 6, 6.0);
  both(2, 10, 0.5, 20, 0.5);
  return 0;
}
