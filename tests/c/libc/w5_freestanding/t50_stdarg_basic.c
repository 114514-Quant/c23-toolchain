// FEATURES: libc.stdarg.va_list libc.stdarg.va_start libc.stdarg.va_arg libc.stdarg.va_end
// MODE: run
// C23 7.16.1-2: va_list traversal
#include <stdarg.h>
#include <stdio.h>

/* Sum of n ints. */
static int sum_ints(int n, ...) {
  va_list ap;
  va_start(ap, n);
  int s = 0;
  for (int i = 0; i < n; i++) s += va_arg(ap, int);
  va_end(ap);
  return s;
}

/* Print n doubles space-separated, then a newline. */
static void show_doubles(int n, ...) {
  va_list ap;
  va_start(ap, n);
  for (int i = 0; i < n; i++) {
    double d = va_arg(ap, double);
    printf("%d", (int)d);
    if (i + 1 < n) printf(" ");
  }
  printf("\n");
  va_end(ap);
}

int main(void) {
  if (sum_ints(0) != 0) return 1;
  if (sum_ints(3, 1, 2, 3) != 6) return 2;
  if (sum_ints(3, 10, 20, 30) != 60) return 3;
  if (sum_ints(1, -7) != -7) return 4;
  show_doubles(3, 1.5, 2.5, 3.5);
  return 0;
}
