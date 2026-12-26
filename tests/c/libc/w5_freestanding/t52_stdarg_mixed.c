// FEATURES: libc.stdarg.va_arg
// MODE: run
// C23 7.16.1.3: va_arg with mixed types
#include <stdarg.h>
#include <stdio.h>

static long long mix(int n, ...) {
  va_list ap;
  va_start(ap, n);
  int i = va_arg(ap, int);
  double d = va_arg(ap, double);
  long long l = va_arg(ap, long long);
  unsigned u = va_arg(ap, unsigned);
  char *s = va_arg(ap, char *);
  va_end(ap);
  printf("%d %d %lld %u %s\n", i, (int)(d * 10), l, u, s);
  return i + (long long)(d * 10) + l + u;
}

int main(void) {
  if (mix(5, 7, 1.25, 3000000000LL, 42u, "end") != 3000000061LL) return 1;
  return 0;
}
