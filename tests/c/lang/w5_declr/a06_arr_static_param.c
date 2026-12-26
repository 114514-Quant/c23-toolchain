// FEATURES: lang.decl.array-param-static
// ORACLE: any
#include <stdio.h>
static int first2(const int a[static 2]) { return a[0] + a[1]; }
int main(void) {
  int a[3] = {30, 12, 5};
  printf("%d\n", first2(a));
  return 0;
}
