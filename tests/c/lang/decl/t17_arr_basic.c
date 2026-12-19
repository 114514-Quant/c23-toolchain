// FEATURES: lang.decl.array-declarator
// ORACLE: any
#include <stdio.h>
int main(void) {
  int a[5];
  for (int i = 0; i < 5; i++)
    a[i] = i * i;
  int s = 0;
  for (int i = 0; i < 5; i++)
    s += a[i];
  printf("%d %d %d\n", a[0], a[4], s);
  return 0;
}
