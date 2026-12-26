// FEATURES: lang.expr.assign
// ORACLE: any
#include <stdio.h>
#include <stdbool.h>
int main(void) {
  int x;
  x = 5;
  printf("%d\n", x);
  /* assignment yields the assigned value */
  printf("%d\n", x = 7);
  /* chained assignment, right associative */
  int a, b, c;
  a = b = c = 9;
  printf("%d %d %d\n", a, b, c);
  /* assignment value usable in arithmetic */
  int y = (x = 3) + 1;
  printf("%d %d\n", x, y);
  /* assignment of pointer */
  int arr[3] = {1, 2, 3};
  int *p = arr;
  p = p + 1;
  printf("%d\n", *p);
  /* bool assignment converts to 0/1 */
  bool t = 5;
  printf("%d\n", t);
  t = 0;
  printf("%d\n", t);
  return 0;
}
