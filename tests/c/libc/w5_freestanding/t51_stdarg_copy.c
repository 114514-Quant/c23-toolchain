// FEATURES: libc.stdarg.va_copy
// MODE: run
// C23 7.16.1.4: va_copy
#include <stdarg.h>

/* Sum of n ints, computed twice via a copied va_list to prove both give the
   same total. */
static int sum_twice(int n, ...) {
  va_list ap, copy;
  va_start(ap, n);
  va_copy(copy, ap);
  int s1 = 0, s2 = 0;
  for (int i = 0; i < n; i++) s1 += va_arg(ap, int);
  for (int i = 0; i < n; i++) s2 += va_arg(copy, int);
  va_end(copy);
  va_end(ap);
  return s1 == s2 ? s1 : -1;
}

/* Re-uses one va_list after copying: the original continues where it was. */
static int first_two_then_rest(int n, ...) {
  va_list ap, copy;
  va_start(ap, n);
  int a = va_arg(ap, int);
  va_copy(copy, ap);
  int b = va_arg(ap, int);
  int rest = 0;
  for (int i = 2; i < n; i++) rest += va_arg(ap, int);
  int b2 = va_arg(copy, int);
  va_end(copy);
  va_end(ap);
  return a * 1000 + b * 100 + b2 * 10 + rest;
}

int main(void) {
  if (sum_twice(4, 1, 2, 3, 4) != 10) return 1;
  if (sum_twice(0) != 0) return 2;
  if (sum_twice(3, 100, 200, 300) != 600) return 3;
  /* a=1, b=2, copy sees 2, rest=3+4=7 -> 1000+200+20+7 = 1227 */
  if (first_two_then_rest(5, 1, 2, 3, 4, 0) != 1227) return 4;
  return 0;
}
