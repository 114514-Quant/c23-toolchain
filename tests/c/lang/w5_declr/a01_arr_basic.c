// FEATURES: lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[5];
  for (int i = 0; i < 5; i++) a[i] = i * i;
  printf("%d %d %d\n", a[0], a[3], a[4]);
  return 0;
}
