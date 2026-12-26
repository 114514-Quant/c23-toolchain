// FEATURES: lang.expr.relational lang.expr.pointer-arith
// ORACLE: any
#include <stdio.h>
int main(void) {
  int arr[5] = {10, 20, 30, 40, 50};
  int *p = &arr[1], *q = &arr[3];
  printf("%d\n", p < q);
  printf("%d\n", p > q);
  printf("%d\n", p == q);
  printf("%d\n", p != q);
  printf("%d\n", p == arr + 1);
  printf("%d\n", q - p);   /* 2 */
  const char *s = "abc";
  const char *t = "abc";
  printf("%d\n", s == s);
  printf("%d\n", *s == *t);
  return 0;
}
