// FEATURES: lang.decl.typeof
// MODE: run
// ORACLE: gcc
#include <stdio.h>
int a[10];
int main(void) {
  typeof(a) b = {1, 2, 3};
  typeof(&a[0]) p = b;
  printf("%d %d %d\n", (int)sizeof b, (int)(sizeof b / sizeof b[0]), *p);
  return 0;
}
