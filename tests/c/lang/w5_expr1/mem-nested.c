// FEATURES: lang.expr.member
// ORACLE: any
#include <stdio.h>
struct In { int x; int y; };
struct Out { struct In in; int arr[3]; };
int main(void) {
  struct Out o = {{1, 2}, {3, 4, 5}};
  o.in.x = 10;
  o.arr[1] = 40;
  printf("%d %d %d %d\n", o.in.x, o.in.y, o.arr[1], (int)sizeof(struct Out));
  return 0;
}
