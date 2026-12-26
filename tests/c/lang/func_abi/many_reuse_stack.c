// FEATURES: lang.func.many-args lang.expr.call lang.stmt.for
// ORACLE: any
#include <stdio.h>
static long f10(int a, int b, int c, int d, int e, int f, int g, int h, int i, int j) {
  long s = 0;
  for (int k = 0; k < 2; k++)
    s += a + b + c + d + e + f + g + h + i + j;
  return s + (a - b) + (c - d) + (e - f) + (g - h) + (i - j);
}
int main(void) {
  printf("%ld\n", f10(1, 2, 3, 4, 5, 6, 7, 8, 9, 10));
  printf("%ld\n", f10(10, 9, 8, 7, 6, 5, 4, 3, 2, 1));
  return 0;
}
