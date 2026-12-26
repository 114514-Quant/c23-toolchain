// FEATURES: libc.stdarg.va_arg lang.func.many-args libc.stdarg.va_start
// MODE: run
#include <stdarg.h>

/* 12 integer arguments: 6 fit in the register save area, 6 in the overflow
   area, exercising the whole System V AMD64 va_list layout. */
static long vtotal(int n, ...) {
  va_list ap;
  long total = 0;
  va_start(ap, n);
  for (int i = 0; i < n; i++) total += va_arg(ap, long);
  va_end(ap);
  return total;
}

int main(void) {
  if (vtotal(12, 1L, 2L, 3L, 4L, 5L, 6L, 7L, 8L, 9L, 10L, 11L, 12L) != 78) return 1;
  if (vtotal(6, 100L, 100L, 100L, 100L, 100L, 100L) != 600) return 2;
  if (vtotal(7, 1L, 2L, 3L, 4L, 5L, 6L, 7000000000L) != 7000000021L) return 3;
  if (vtotal(0) != 0) return 4;
  return 0;
}
