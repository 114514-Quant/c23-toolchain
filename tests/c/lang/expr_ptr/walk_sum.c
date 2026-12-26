// walk an array with a pointer and sum
// FEATURES: lang.expr.pointer-arith lang.expr.subscript
// MODE: run
#include <stdio.h>
int main(void) {
  int a[6] = {1, 2, 3, 4, 5, 6};
  int *p = a, *end = a + 6;
  int sum = 0;
  while (p < end) { sum += *p; p++; }
  printf("%d\n", sum);
  int *q = end - 1;
  int cnt = 0;
  while (q >= a) { cnt++; q--; }
  printf("%d\n", cnt);
  return 0;
}
