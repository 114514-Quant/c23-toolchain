// FEATURES: lang.func.varargs lang.func.va-copy
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* a vprintf-style helper: receives a va_list, not ... */
static int vsum_helper(int n, va_list ap) {
  int s = 0;
  for (int i = 0; i < n; i++)
    s += va_arg(ap, int);
  return s;
}

static int vsum(int n, ...) {
  va_list ap;
  int r;
  va_start(ap, n);
  r = vsum_helper(n, ap);
  va_end(ap);
  return r;
}

int main(void) {
  printf("%d\n", vsum(3, 5, 6, 7));
  printf("%d\n", vsum(6, 1, 1, 1, 1, 1, 1));
  return 0;
}
