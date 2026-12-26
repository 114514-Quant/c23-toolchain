// FEATURES: lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
/* qualifiers in an array parameter declarator apply to the element type */
static int sum(const int a[restrict 3], int n) {
  int s = 0;
  for (int i = 0; i < n; i++) s += a[i];
  return s;
}
int main(void) {
  int a[3] = {10, 20, 12};
  printf("%d\n", sum(a, 3));
  return 0;
}
