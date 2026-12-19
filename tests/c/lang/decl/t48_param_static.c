// FEATURES: lang.decl.array-param-static
// ORACLE: any
#include <stdio.h>
static int first4(const int a[static 4]) {
  return a[0] + a[1] + a[2] + a[3];
}
int main(void) {
  int a[6] = {1, 2, 3, 4, 5, 6};
  int b[4] = {10, 20, 30, 40};
  printf("%d %d\n", first4(a), first4(b));
  printf("%d\n", first4(a + 2));
  return 0;
}
