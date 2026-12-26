// FEATURES: lang.decl.array-declarator lang.decl.function-declarator
// ORACLE: any
#include <stdio.h>
static void bump(int a[], int n) {
  for (int i = 0; i < n; i++) a[i] += 1;
}
int main(void) {
  int a[3] = {1, 2, 3};
  bump(a, 3);
  printf("%d %d %d\n", a[0], a[1], a[2]);
  return 0;
}
