// FEATURES: lang.expr.incdec lang.expr.pointer-arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  int arr[4] = {10, 20, 30, 40};
  int *p = arr;
  printf("%d\n", *p++);
  printf("%d\n", *p);
  printf("%d\n", *++p);
  printf("%d\n", *p--);
  printf("%d\n", *p);
  /* walk with post-increment */
  int sum = 0;
  int *q = arr;
  int n = 0;
  while (n < 4) { sum += *q++; n++; }
  printf("%d\n", sum);
  /* pointer difference after increments */
  int *r = arr;
  r++; r++; r++;
  printf("%ld\n", r - arr);
  return 0;
}
