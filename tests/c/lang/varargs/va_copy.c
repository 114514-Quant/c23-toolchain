// FEATURES: lang.func.varargs lang.func.va-copy
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* consume n ints from ap, return the sum */
static int consume(int n, va_list *ap) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s += va_arg(*ap, int);
  return s;
}

static int vsum(int n, ...) {
  va_list ap, copy;
  int a, b;
  va_start(ap, n);
  va_copy(copy, ap);
  a = consume(n / 2, &ap);      /* first args via the original */
  b = consume(n - n / 2, &copy); /* copy still points at the start */
  va_end(copy);
  va_end(ap);
  return a + b;
}

int main(void) {
  printf("%d\n", vsum(4, 1, 2, 3, 4));
  printf("%d\n", vsum(5, 10, 20, 30, 40, 50));
  return 0;
}
