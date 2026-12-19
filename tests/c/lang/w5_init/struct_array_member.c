// FEATURES: lang.init.struct lang.init.zero-fill
// ORACLE: any
#include <stdio.h>
struct S { int n; int arr[3]; };
int main(void) {
  struct S s1 = {1};
  struct S s2 = {2, {5, 6}};
  printf("%d %d %d %d\n", s1.n, s1.arr[0], s1.arr[2], s2.arr[1]);
  return 0;
}
