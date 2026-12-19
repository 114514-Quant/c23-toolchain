// FEATURES: lang.func.many-args lang.expr.call lang.expr.arith
// ORACLE: any
#include <stdio.h>
static long wsum12(int a1, int a2, int a3, int a4, int a5, int a6,
                   int a7, int a8, int a9, int a10, int a11, int a12) {
  return (long)a1 * 1 + a2 * 2 + a3 * 3 + a4 * 4 + a5 * 5 + a6 * 6 +
         a7 * 7 + a8 * 8 + a9 * 9 + a10 * 10 + a11 * 11 + a12 * 12;
}
int main(void) {
  printf("%ld\n", wsum12(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12));
  printf("%ld\n", wsum12(12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1));
  return 0;
}
