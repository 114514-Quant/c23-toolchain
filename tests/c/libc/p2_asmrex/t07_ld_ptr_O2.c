/* t07: long double arrays and structs accessed through pointers at -O2, where
   the compiler keeps the pointers in r12-r15 across x87 loads/stores. */
#include <stdio.h>
// FEATURES: lang.type.long-double lang.decl.struct libc.stdio.printf

struct S { long double v; int tag; };

static long double sum(const long double *a, int n) {
  long double s = 0;
  for (int i = 0; i < n; i++) s += a[i];
  return s;
}

int main(void) {
  long double a[5] = { 1.5L, 2.25L, 0.5L, 4.0L, -1.0L };
  struct S s1 = { 9.75L, 7 }, s2 = { 0, 0 };
  const long double *p = a;
  long double t = 0;
  for (int i = 0; i < 5; i++) t += p[i] * 2.0L;
  s2.v = s1.v + t;
  s2.tag = s1.tag + 1;
  printf("%.4Lf %.4Lf %d\n", sum(a, 5), s2.v, s2.tag);
  if (sum(a, 5) != 7.25L) return 1;
  if (s2.v != 24.25L || s2.tag != 8) return 1;
  return 0;
}
