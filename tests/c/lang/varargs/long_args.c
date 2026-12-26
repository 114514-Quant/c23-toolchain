// FEATURES: lang.func.varargs lang.type.int-sizes
// MODE: run
#include <stdio.h>
#include <stdarg.h>

/* 64-bit integer variadic arguments */
static long lsum(int n, ...) {
  va_list ap;
  long s = 0;
  va_start(ap, n);
  for (int i = 0; i < n; i++)
    s += va_arg(ap, long);
  va_end(ap);
  return s;
}

static unsigned ucount(int n, ...) {
  va_list ap;
  unsigned s = 0;
  va_start(ap, n);
  for (int i = 0; i < n; i++)
    s += (unsigned)va_arg(ap, unsigned);
  va_end(ap);
  return s;
}

int main(void) {
  printf("%ld\n", lsum(3, 1000000000L, 2000000000L, 3000000000L));
  printf("%ld\n", lsum(2, -1L, 1L));
  printf("%u\n", ucount(3, 1u, 2u, 3u));
  printf("%u\n", ucount(2, 3000000000u, 1000000000u));
  return 0;
}
