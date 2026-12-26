// FEATURES: lang.func.varargs lang.func.many-args
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* 14 variadic ints: 5 in registers, 9 on the stack */
static int sum14(int a, ...) {
  va_list ap;
  int s = a;
  va_start(ap, a);
  for (int i = 0; i < 14; i++)
    s += va_arg(ap, int);
  va_end(ap);
  return s;
}

int main(void) {
  printf("%d\n", sum14(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15));
  printf("%d\n", sum14(0, -1, -2, -3, -4, -5, -6, -7, -8, -9, -10, -11, -12, -13, -14));
  return 0;
}
