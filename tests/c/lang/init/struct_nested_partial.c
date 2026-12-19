// FEATURES: lang.init.struct lang.init.zero-fill
#include <stdio.h>
struct In { int a, b; };
struct Out { struct In in; int c; struct In arr[2]; };
int main(void) {
  struct Out o1 = {{1}, 5};
  struct Out o2 = {9};
  struct Out o3 = {1, 2, 3, 4, 5, 6};
  printf("%d %d %d\n", o1.in.a, o1.in.b, o1.c);
  printf("%d %d\n", o1.arr[0].a, o1.arr[0].b);
  printf("%d %d %d\n", o2.in.a, o2.in.b, o2.c);
  printf("%d %d %d %d %d %d %d\n", o3.in.a, o3.in.b, o3.c, o3.arr[0].a, o3.arr[0].b, o3.arr[1].a, o3.arr[1].b);
  return 0;
}
