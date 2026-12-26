// FEATURES: lang.func.varargs lang.func.many-args
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* 1 named + 10 variadic ints: 5 in registers, 5 on the stack */
static int sum11(int a0, ...) {
  va_list ap;
  int s = a0;
  va_start(ap, a0);
  for (int i = 0; i < 10; i++)
    s += va_arg(ap, int);
  va_end(ap);
  return s;
}

int main(void) {
  printf("%d\n", sum11(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11));
  printf("%d\n", sum11(100, 200, 300, 400, 500, 600, 700, 800, 900, 1000, 1100));
  return 0;
}
