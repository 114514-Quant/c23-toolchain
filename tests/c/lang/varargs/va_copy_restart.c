// FEATURES: lang.func.varargs lang.func.va-copy
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* read n ints twice from two independent copies of the same list */
static int twice(int n, ...) {
  va_list ap, copy;
  int first = 0, second = 0;
  va_start(ap, n);
  va_copy(copy, ap);
  for (int i = 0; i < n; i++)
    first += va_arg(ap, int);
  for (int i = 0; i < n; i++)
    second += va_arg(copy, int);
  va_end(copy);
  va_end(ap);
  return first * 1000 + second;
}

int main(void) {
  printf("%d\n", twice(3, 1, 2, 3));
  printf("%d\n", twice(1, 7));
  return 0;
}
